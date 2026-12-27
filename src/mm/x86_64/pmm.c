
#include <stdint.h>
#include <stdbool.h>
#include <limine.h>
#include <stddef.h>
#include "../../drivers/x86_64/serial/serial.h"

#define PAGE_SIZE 4096ULL
#define PAGE_MASK (PAGE_SIZE - 1)

#define PMM_MAX_PHYS_ADDR (4ULL * 1024 * 1024 * 1024)
#define BITMAP_SIZE (PMM_MAX_PHYS_ADDR / PAGE_SIZE / 8)

uint8_t bitmap[BITMAP_SIZE];

__attribute__((used, section(".limine_requests")))
static volatile struct limine_memmap_request memmap_request = {
    .id = LIMINE_MEMMAP_REQUEST,
    .revision = 0,
    .response = NULL
};

uint64_t get_memmap(void) {
    if (memmap_request.response == NULL) {
        serial_print_string("No Response from Limine MEMMAP!\n");
        return 0;
    }

    uintptr_t address = (uintptr_t)memmap_request.response;
    serial_print_string("MEMMAP response successful!\n");
    serial_print_hex(address);
    return address;
}

uint64_t get_entry_count(void) {
    if (memmap_request.response == NULL) {
        serial_print_string("Entry NULL!\n");
        return 0;
    }

    uint64_t entries = memmap_request.response->entry_count;
    serial_print_string("\n");
    serial_print_dec(entries);
    serial_print_string("\n");

    return entries;
}

void test(void) {
    uint64_t entries = get_entry_count();
    uint64_t page_count;
    uint64_t page_count_overall = 0;
    uint64_t highest_usable_end = 0;

    for (uint64_t a = 0; a < entries; a++) {
        uint64_t base = memmap_request.response->entries[a]->base;
        uint64_t length = memmap_request.response->entries[a]->length;
        uint64_t type = memmap_request.response->entries[a]->type;

        uint64_t end = base + length;

        if (type == LIMINE_MEMMAP_USABLE) {

            if (end > highest_usable_end) {
                highest_usable_end = end;
            }

            uint64_t aligned_start = (base + PAGE_MASK) & ~PAGE_MASK;
            uint64_t aligned_end = end & ~PAGE_MASK;

            if (aligned_end > aligned_start) {
                page_count = (aligned_end - aligned_start) / PAGE_SIZE;
                page_count_overall += page_count;
            }
        }
    }

    serial_print_string("\nTOTAL PAGE COUNT: ");
    serial_print_dec(page_count_overall);

    serial_print_string("\nHIGHEST USABLE ADDRESS: ");
    serial_print_hex(highest_usable_end);

    serial_print_string("\nBITMAP CAPACITY: ");
    serial_print_hex(PMM_MAX_PHYS_ADDR);

    serial_print_string("\n");
}

void get_entry_type(void) {
    uint64_t entries = get_entry_count();

    for (uint64_t a = 0; a < entries; a++) {
        uint64_t base = memmap_request.response->entries[a]->base;
        uint64_t length = memmap_request.response->entries[a]->length;
        uint64_t type = memmap_request.response->entries[a]->type;

        serial_print_string("ENTRY: ");
        serial_print_dec(a);

        serial_print_string(" BASE: ");
        serial_print_hex(base);

        serial_print_string(" LENGTH: ");
        serial_print_hex(length);

        serial_print_string(" TYPE: ");
        serial_print_dec(type);

        serial_print_string("\n");
    }

    test();
}



void pmm_mark_free(uint64_t page) {
    if (page >= BITMAP_SIZE * 8)
        return;

    bitmap[page / 8] &= ~(1U << (page % 8));
}

void pmm_mark_used(uint64_t page) {
    if (page >= BITMAP_SIZE * 8)
        return;

    bitmap[page / 8] |= (1U << (page % 8));
}
void pmm_init(void) {
    serial_print_string("PMM: START\n");

    for (volatile uint64_t i = 0; i < BITMAP_SIZE; i++) {
        bitmap[i] = 0xFF;
    }

    if (memmap_request.response == NULL) {
        serial_print_string("PMM: NO MEMMAP\n");
        return;
    }

    serial_print_string("PMM: MEMMAP FOUND\n");

    uint64_t entries = memmap_request.response->entry_count;

    for (uint64_t i = 0; i < entries; i++) {

        struct limine_memmap_entry *entry =
        memmap_request.response->entries[i];

        if (entry->type != LIMINE_MEMMAP_USABLE)
            continue;

        uint64_t base = entry->base;
        uint64_t end = base + entry->length;

        uint64_t aligned_start =
        (base + PAGE_MASK) & ~PAGE_MASK;

        uint64_t aligned_end = end & ~PAGE_MASK;

        if (aligned_start >= PMM_MAX_PHYS_ADDR)
            continue;

        if (aligned_end > PMM_MAX_PHYS_ADDR)
            aligned_end = PMM_MAX_PHYS_ADDR;

        for (uint64_t address = aligned_start;
            address < aligned_end;
            address += PAGE_SIZE) {

                pmm_mark_free(address / PAGE_SIZE);
            }
    }

    serial_print_string("PMM: COMPLETE\n");
}
uint64_t pmm_page_alloc(void){

    for(uint64_t i = 0 ; i < BITMAP_SIZE ; i++){

        for (uint64_t a = 0; a < 8; a++) {
            uint64_t page = (i * 8) + a;
            uint64_t p_address = page * PAGE_SIZE;
            bool bit = (bitmap[i] >> a) & 1;
            if (bit == 1) {
                continue;
            }

            pmm_mark_used(page);
            serial_print_dec(page);
            return p_address;
      }
    }
    return 0;

}
void pmm_free_page(uint64_t address){


    if((address & PAGE_MASK) == 0x000){
      if (address >= PMM_MAX_PHYS_ADDR) {
          return;
      }
        uint64_t page = address/PAGE_SIZE;
        uint64_t index = page/8;
        if((bitmap[index] >> (page%8) & 1) == 0){
            return;
        }
        pmm_mark_free(address/PAGE_SIZE);
    }
}
