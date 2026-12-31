
#include <limine.h>
#include <stdint.h>
#include <stddef.h>
#include "../serial/serial.h"
// i hate my life it makes me write ACPI. -D
__attribute__((used, section(".limine_requests")))
static volatile struct limine_rsdp_request rsdp_request = {
    .id = LIMINE_RSDP_REQUEST,
    .revision = 0,
    .response = NULL
};

__attribute__((packed))
struct rsdp_table {
    char signature[8];

    uint8_t checksum;

    char oem_id[6];

    uint8_t revision;

    uint32_t rsdt_address;
    
    
};

uintptr_t get_rsdp_address(void) {
    if (rsdp_request.response == NULL) {
        serial_print_string("[ACPI] RSDP response missing!\n");
        return 0;
    }

    uintptr_t address = (uintptr_t)rsdp_request.response->address;

    serial_print_string("[ACPI] RSDP response received!\n");



    return address;
}
// Do NOT Touch this if you dont know what you are doing.
uint64_t validate_rsdp_signature(void) {
    uintptr_t address = get_rsdp_address();

    if (address == 0) {
        return 0;
    }

    struct rsdp_table *rsdp = (struct rsdp_table *)address;

    const char expected_signature[8] = {
        'R', 'S', 'D', ' ', 'P', 'T', 'R', ' '
    };

    for (int i = 0; i < 8; i++) {
        if (rsdp->signature[i] != expected_signature[i]) {
            serial_print_string("[ACPI] Invalid RSDP signature!\n");
            return 0;
        }
    }

    serial_print_string("[ACPI] RSDP signature valid!\n");
    return 1;
}
uint64_t validate_checksum_ACPI_old(void){
    uintptr_t address = get_rsdp_address();

    struct rsdp_table *rsdp = (struct rsdp_table *)address;
    uint8_t checksum = 0;
    for(uint64_t i = 0; i < 20 ; i++){
         // do NOT touch this shit, this just works out of pure luck and bullshit. (Fixed but still dont touch)
        checksum = checksum + ((uint8_t *)rsdp)[i];
    }
    if(checksum%256 == 0){
        serial_print_string("Checksum Valid!");
        return 0;
    } else{
        serial_print_string("Checksum Invalid!");
        return 1;
    }
    
}
