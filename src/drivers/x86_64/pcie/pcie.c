#include "pcie.h"
#include <stdint.h>
#include "../../../arch/x86_64/io/io.h"
#include "../serial/serial.h"

#define ENABLE_BIT 0x80000000u

pci_device pci_devices[PCI_MAX_DEVICES];
uint32_t   pci_device_count = 0;

static uint32_t pcie_make_address(uint8_t bus, uint8_t device, uint8_t function, uint16_t offset){
    return ENABLE_BIT
        | ((uint32_t)bus << 16)
        | ((uint32_t)(device & 0x1Fu) << 11)
        | ((uint32_t)(function & 0x07u) << 8)
        | ((uint32_t)offset & 0xFCu);
}

uint32_t pcie_read32(uint8_t bus, uint8_t device, uint8_t function, uint16_t offset){
    if(offset > 0xFF){
        return 0xFFFFFFFFu;
    }
    outl(PCIE_CONFIG_ADDRESS, pcie_make_address(bus, device, function, offset));
    return inl(PCIE_CONFIG_DATA);
}

void pcie_write32(uint8_t bus, uint8_t device, uint8_t function, uint16_t offset, uint32_t value){
    if(offset > 0xFF){
        return;
    }
    outl(PCIE_CONFIG_ADDRESS, pcie_make_address(bus, device, function, offset));
    outl(PCIE_CONFIG_DATA, value);
}

int pcie_get_bar(uint8_t bus, uint8_t device, uint8_t function,
                 uint8_t bar_index, pci_bar *out){
    if(out == 0 || bar_index > 5){
        return -1;
    }

    uint16_t offset   = (uint16_t)(PCI_BAR0 + 4u * bar_index);
    uint32_t original = pcie_read32(bus, device, function, offset);

    if(original & 1u){
        return -1;                          /* I/O BAR */
    }
    if(((original >> 1) & 3u) == 2u){
        return -1;                          /* 64-bit BAR */
    }

    /* Disable I/O and memory decoding while sizing */
    uint32_t command = pcie_read32(bus, device, function, PCI_COMMAND) & 0xFFFFu;
    pcie_write32(bus, device, function, PCI_COMMAND, command & ~0x3u);

    pcie_write32(bus, device, function, offset, 0xFFFFFFFFu);
    uint32_t readback = pcie_read32(bus, device, function, offset);
    pcie_write32(bus, device, function, offset, original);

    pcie_write32(bus, device, function, PCI_COMMAND, command);

    uint32_t mask = readback & ~0xFu;
    uint32_t base = original & ~0xFu;
    if(mask == 0 || base == 0){
        return -1;
    }

    out->bar  = original;
    out->base = base;
    out->size = ~mask + 1u;
    return 0;
}

static void print_hex(uint32_t value, uint8_t digits){
    static const char hex[] = "0123456789ABCDEF";
    for(int shift = (digits - 1) * 4; shift >= 0; shift -= 4){
        serial_print((uint8_t)hex[(value >> shift) & 0xFu]);
    }
}

/* Returns -1 if nothing is there, otherwise the header type byte. */
static int pcie_check_function(uint8_t bus, uint8_t dev, uint8_t func){
    uint32_t id = pcie_read32(bus, dev, func, 0x00);
    uint16_t vendor = (uint16_t)(id & 0xFFFFu);
    if(vendor == 0xFFFFu){
        return -1;
    }

    uint32_t class_reg = pcie_read32(bus, dev, func, 0x08);
    uint32_t hdr_reg   = pcie_read32(bus, dev, func, 0x0C);
    uint8_t header     = (uint8_t)(hdr_reg >> 16);

    if(pci_device_count < PCI_MAX_DEVICES){
        pci_device *d = &pci_devices[pci_device_count++];
        d->bus         = bus;
        d->dev         = dev;
        d->func        = func;
        d->header_type = header;
        d->vendor_id   = vendor;
        d->device_id   = (uint16_t)(id >> 16);
        d->class_code  = (uint8_t)(class_reg >> 24);
        d->subclass    = (uint8_t)(class_reg >> 16);
        d->prog_if     = (uint8_t)(class_reg >> 8);
    }
    return header;
}

void pcie_scan_all(void){
    pci_device_count = 0;

    for(uint16_t bus = 0; bus < 256; bus++){
        for(uint8_t dev = 0; dev < 32; dev++){
            int header = pcie_check_function((uint8_t)bus, dev, 0);
            if(header < 0){
                continue;
            }
            if(header & 0x80){
                for(uint8_t func = 1; func < 8; func++){
                    pcie_check_function((uint8_t)bus, dev, func);
                }
            }
        }
    }
}

void pcie_dump(void){
    serial_print_string("BB:DD.F VVVV:DDDD  class CC:SS:PI  hdr\n");
    for(uint32_t i = 0; i < pci_device_count; i++){
        const pci_device *d = &pci_devices[i];
        print_hex(d->bus, 2);  serial_print(':');
        print_hex(d->dev, 2);  serial_print('.');
        print_hex(d->func, 1); serial_print(' ');
        print_hex(d->vendor_id, 4); serial_print(':');
        print_hex(d->device_id, 4);
        serial_print_string("  class ");
        print_hex(d->class_code, 2); serial_print(':');
        print_hex(d->subclass, 2);   serial_print(':');
        print_hex(d->prog_if, 2);
        serial_print_string("  ");
        print_hex(d->header_type, 2);
        serial_print_string("\n");
    }
    serial_print_string("devices: ");
    print_hex(pci_device_count, 2);
    serial_print_string("\n");
}
