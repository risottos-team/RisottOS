#ifndef R_CPUID_H
#define R_CPUID_H
#include <stdint.h>
#include <stdbool.h>
struct cpuid_result {
    uint32_t eax;
    uint32_t ebx;
    uint32_t ecx;
    uint32_t edx;
};
uint64_t cpuid_init(void);

#endif
