#ifndef R_SSE_H
#define R_SSE_H
#include <stdint.h>
#include <stdbool.h>
struct sse_support {
    bool SSE1_COMP;
    bool SSE2_COMP;
};
struct sse_support sse_support_check(void);
uint8_t sse_init(void);


#endif
