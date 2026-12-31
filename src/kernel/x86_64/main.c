
#include <limine.h>
#include <stdint.h>
#include <stddef.h>

#include "../../arch/x86_64/idt.h"
#include "../../mm/x86_64/pmm.h"
#include "arch/x86_64/gdt.h"
#include "drivers/x86_64/serial/serial.h"
#include "drivers/x86_64/framebuffer/framebuffer.h"
#include "drivers/x86_64/pcie/pcie.h"
#include "drivers/x86_64/acpi/acpi.h"
#include "../../arch/x86_64/cpuid.h"
#include "../../arch/x86_64/sse/sse.h"

LIMINE_BASE_REVISION(3);

__attribute__((used, section(".limine_requests_start")))
LIMINE_REQUESTS_START_MARKER

__attribute__((used, section(".limine_requests")))

static volatile struct limine_framebuffer_request framebuffer_request = {
  .id = LIMINE_FRAMEBUFFER_REQUEST,
  .revision = 0
};

__attribute__((used, section(".limine_requests_end")))
LIMINE_REQUESTS_END_MARKER


#define LINE_MAX 64

static void halt_forever(void) {
  for (;;) {
    __asm__ volatile("hlt");
  }
}

static int str_equal(const char *a, const char *b) {
  while (*a && *a == *b) {
    a++;
    b++;
  }
  return *a == *b;
}

static void handle_command(const char *line) {
  if (line[0] == '\0') {
    return;
  }
  if (str_equal(line, "help")) {
    serial_print_string("commands: help, pci, rescan\n");
  } else if (str_equal(line, "pci")) {
    pcie_dump();
  } else if (str_equal(line, "rescan")) {
    pcie_scan_all();
    pcie_dump();
  } else {
    serial_print_string("unknown command: ");
    serial_print_string(line);
    serial_print_string("\n");
  }
}

/* Reads one line from serial with backspace support. */
static void read_line(char *buffer, int max) {
  int i = 0;
  for (;;) {
    uint8_t c = (uint8_t)serial_read();

    if (c == '\r' || c == '\n') {
      buffer[i] = '\0';
      serial_print_string("\n");
      return;
    }
    if (c == 0x7F || c == 0x08) {
      if (i > 0) {
        i--;
        serial_print_string("\b \b");
      }
      continue;
    }
    if (c >= 32 && c < 127 && i < max - 1) {
      buffer[i++] = (char)c;
      serial_print(c);
    }
  }
}

void kernel_main(void) {
  /* Serial first, so every failure below can be reported. */
  serial_init();
  serial_print_string("Hello RisottOS Serial X64\n");
  cpuid_init();
  gdt_init();

  if(sse_init() == 0){
    serial_print_string("[SSE]SSE Successfully Enabled\n");
  }
  idt_init();
  

  // asm volatile ("xorps %%xmm0, %%xmm0" ::: "xmm0"); Tests to check if SSE works, and if IDT throws an error or not.
  // asm volatile ("pxor %%xmm0, %%xmm0" ::: "xmm0");

  serial_print_string("[IDT] Loaded!\n");
  if (framebuffer_request.response == NULL ||
      framebuffer_request.response->framebuffer_count == 0) {
    serial_print_string("error: no framebuffer\n");
    halt_forever();
  }

  struct limine_framebuffer *fb =
  framebuffer_request.response->framebuffers[0];

  if (fb->bpp != 32 || fb->memory_model != LIMINE_FRAMEBUFFER_RGB) {
    serial_print_string("error: unsupported framebuffer format\n");
    halt_forever();
  }

  framebuffer_init(fb);
  framebuffer_clear(0x003060B0);

  pcie_scan_all();
  pcie_dump();
  uint64_t rsdp_address = get_rsdp_address();
  serial_print_hexNL(rsdp_address);
  validate_rsdp_signature();
  validate_checksum_ACPI_old();
  serial_print_string("PMM Initializing!\n");
  pmm_init();
  serial_print_string("\ntype 'help' for commands\n");

  char buffer[LINE_MAX];
  for (;;) {
    serial_print_string("> ");
    read_line(buffer, LINE_MAX);
    handle_command(buffer);
  }
}
