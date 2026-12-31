#include <stdint.h>
#include "../../drivers/x86_64/serial/serial.h"
void exception_error_handler(uint64_t vector, uint64_t error_code) {
    serial_print_string("[EXCEPTION START]RisottOS gio!\n");
    serial_print_string("[EXCEPTION] Vector:");
    serial_print_dec(vector);
    serial_print_string("\n");
    serial_print_string("[EXCEPTION]Error Code:");
    serial_print_dec(error_code);
    serial_print_string("[EXCEPTION END]\n");
    __asm__ volatile("cli;");
    while (1) {
        __asm__ volatile("hlt;");
    }
}
