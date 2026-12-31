#include "sse.h"
#include "../../../drivers/x86_64/serial/serial.h"
#include "../cpuid.h"
#include <stdint.h>
#include <stdbool.h>

extern void sse_enable(void);

struct sse_support sse_support_check(void){
    struct sse_support support;
    uint64_t sse_support = cpuid_init();
    if(sse_support == 0){
        serial_print_string("[SSE Fatal] You Cannot enable SSE if the CPU doesnt support it!");
        support.SSE1_COMP = false;
        support.SSE2_COMP = false;
        return support;
    } else if(sse_support == 1){
        support.SSE1_COMP = true;
        support.SSE2_COMP = false;
        return support;
    } else if (sse_support == 2) {
        support.SSE1_COMP = true;
        support.SSE2_COMP = true;
        return support;
    }

}
uint8_t sse_init(void){
    struct sse_support support;
    support = sse_support_check();

    if(support.SSE1_COMP == false){
        serial_print_string("[SSE Fatal] You Cannot enable SSE if the CPU doesnt support it!");
        return 1;
    } else if((support.SSE1_COMP == true) && (support.SSE2_COMP == true)){
        // SSE2 should be enabled from here
        sse_enable();
        return 0;
    } else if (support.SSE1_COMP == true) {
        // SSE1 Enabler here
        sse_enable();
        return 0;
    }

}
