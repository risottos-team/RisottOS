#ifndef R_PMM_H
#define R_PMM_H
#include <stdint.h>

uint64_t get_memmap(void);
uint64_t get_entry_count(void);

void get_entry_type(void);
void pmm_init(void);
void pmm_mark_used(uint64_t page);
void pmm_mark_free(uint64_t page);

uint64_t pmm_page_alloc(void);
void pmm_free_page(uint64_t address);


#endif
