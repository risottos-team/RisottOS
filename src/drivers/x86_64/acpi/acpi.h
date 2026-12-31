#ifndef R_ACPI_H
#define R_ACPI_H

// This gets RSDP Address
uintptr_t get_rsdp_address(void);
// This one validates signature(ACPI 1.0 shit)
uint64_t validate_rsdp_signature(void);



// This is function name for validating checksum of ACPI 1.0, do NOT touch also.
uint64_t validate_checksum_ACPI_old(void);

#endif
