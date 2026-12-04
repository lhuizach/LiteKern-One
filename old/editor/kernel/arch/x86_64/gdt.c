#include "gdt.h"

typedef struct {
    u16 limit_low;
    u16 base_low;
    u8  base_mid;
    u8  access;
    u8  granularity;
    u8  base_high;
} __attribute__((packed)) GDTEntry;

typedef struct {
    u16 limit;
    u64 base;
} __attribute__((packed)) GDTDesc;

static GDTEntry gdt[5];
static GDTDesc  gdt_desc;

static void gdt_set(int i, u32 base, u32 limit, u8 access, u8 gran) {
    gdt[i].base_low    = base & 0xFFFF;
    gdt[i].base_mid    = (base >> 16) & 0xFF;
    gdt[i].base_high   = (base >> 24) & 0xFF;
    gdt[i].limit_low   = limit & 0xFFFF;
    gdt[i].granularity  = ((limit >> 16) & 0x0F) | (gran & 0xF0);
    gdt[i].access      = access;
}

extern void gdt_flush(u64 desc_addr);

void gdt_init(void) {
    gdt_set(0, 0, 0,       0x00, 0x00);   // null
    gdt_set(1, 0, 0xFFFFF, 0x9A, 0xA0);   // kernel code 64-bit
    gdt_set(2, 0, 0xFFFFF, 0x92, 0xA0);   // kernel data 64-bit
    gdt_set(3, 0, 0xFFFFF, 0xFA, 0xA0);   // user code 64-bit
    gdt_set(4, 0, 0xFFFFF, 0xF2, 0xA0);   // user data 64-bit

    gdt_desc.limit = sizeof(gdt) - 1;
    gdt_desc.base  = (u64)&gdt;

    gdt_flush((u64)&gdt_desc);
}
