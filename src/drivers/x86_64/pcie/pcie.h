#ifndef R_PCIE_H
#define R_PCIE_H

#include <stdint.h>

#define PCIE_CONFIG_ADDRESS 0xCF8
#define PCIE_CONFIG_DATA    0xCFC

#define PCI_COMMAND         0x04
#define PCI_BAR0            0x10
#define PCI_MAX_DEVICES     64

typedef struct {
    uint8_t  bus;
    uint8_t  dev;
    uint8_t  func;
    uint8_t  header_type;
    uint16_t vendor_id;
    uint16_t device_id;
    uint8_t  class_code;
    uint8_t  subclass;
    uint8_t  prog_if;
} pci_device;

typedef struct {
    uint32_t bar;
    uint32_t base;
    uint32_t size;
} pci_bar;

extern pci_device pci_devices[PCI_MAX_DEVICES];
extern uint32_t   pci_device_count;

/* Config space access (port method, offsets 0-255) */
uint32_t pcie_read32(uint8_t bus, uint8_t device, uint8_t function, uint16_t offset);
void     pcie_write32(uint8_t bus, uint8_t device, uint8_t function, uint16_t offset, uint32_t value);

/* BARs: 32-bit memory BARs only. Returns 0 on success, -1 otherwise. */
int pcie_get_bar(uint8_t bus, uint8_t device, uint8_t function,
                 uint8_t bar_index, pci_bar *out);

/* Enumeration */
void pcie_scan_all(void);
void pcie_dump(void);

#endif
