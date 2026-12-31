#include "cpuid.h"
#include <stdint.h>
#include <stdbool.h>
#include "../../drivers/x86_64/serial/serial.h"
extern void cpuid_start(struct cpuid_result *result);




uint64_t cpuid_init(void){
    struct cpuid_result result;
    cpuid_start(&result);
    // uint32_t eax = result.eax; Unused Variables
    // uint32_t ebx = result.ebx;
    // uint32_t ecx = result.ecx;
    uint32_t edx = result.edx;
    if(((edx & (1U<<25)) != 0) & ((edx & (1U << 26)) != 0)){
        serial_print_string("[CPUID] This CPU Supports SSE and SSE2!\n");
        return 2;
    } else if((edx & (1U << 25)) != 0){
        serial_print_string("[CPUID] This CPU Supports SSE only!\n");
        return 1;
    }
    else {
        serial_print_string("[CPUID] This CPU Doesnt Support SSE!");
        return 0;
    }
}
