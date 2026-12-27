
#include <limine.h>
#include <stdint.h>
#include <stddef.h>
#include "../serial/serial.h"

__attribute__((used, section(".limine_requests")))
static volatile struct limine_rsdp_request rsdp_request = {
    .id = LIMINE_RSDP_REQUEST,
    .revision = 0,
    .response = NULL
};

uintptr_t get_rsdp_address(void) {
    if (rsdp_request.response == NULL) {
        serial_print_string("[ACPI] RSDP response missing!\n");
        return 0;
    }

    uintptr_t address = (uintptr_t)rsdp_request.response->address;

    serial_print_string("[ACPI] RSDP response received!\n");

    /* Print address here using your hexadecimal formatter. */

    return address;
}
