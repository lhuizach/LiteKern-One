#ifndef KERNEL_H
#define KERNEL_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

typedef uint8_t  u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;
typedef int8_t   i8;
typedef int16_t  i16;
typedef int32_t  i32;
typedef int64_t  i64;

static inline u8 inb(u16 port) {
    u8 val;
    __asm__ volatile("inb %1, %0" : "=a"(val) : "Nd"(port));
    return val;
}

static inline void outb(u16 port, u8 val) {
    __asm__ volatile("outb %0, %1" :: "a"(val), "Nd"(port));
}

static inline u16 inw(u16 port) {
    u16 val;
    __asm__ volatile("inw %1, %0" : "=a"(val) : "Nd"(port));
    return val;
}

static inline void outw(u16 port, u16 val) {
    __asm__ volatile("outw %0, %1" :: "a"(val), "Nd"(port));
}

static inline u32 inl(u16 port) {
    u32 val;
    __asm__ volatile("inl %1, %0" : "=a"(val) : "Nd"(port));
    return val;
}

static inline void outl(u16 port, u32 val) {
    __asm__ volatile("outl %0, %1" :: "a"(val), "Nd"(port));
}

static inline void io_wait(void) {
    outb(0x80, 0);
}

static inline void cli_cpu(void) { __asm__ volatile("cli"); }
static inline void sti_cpu(void) { __asm__ volatile("sti"); }
static inline void hlt_cpu(void) { __asm__ volatile("hlt"); }

static inline void hang(void) {
    cli_cpu();
    for (;;) hlt_cpu();
}

typedef struct {
    u32 magic;
    u32 e820_count;
    u32 e820_addr;
    u8  boot_drive;
    u8  _pad[3];
    u32 ramdisk_addr;    /* physical address of FAT32 ramdisk image */
    u32 ramdisk_sectors; /* number of 512-byte sectors in ramdisk */
} __attribute__((packed)) BootInfo;

typedef struct {
    u64 base;
    u64 length;
    u32 type;
    u32 acpi_ext;
} __attribute__((packed)) E820Entry;

#define E820_USABLE    1
#define E820_RESERVED  2
#define E820_ACPI_RECL 3
#define E820_ACPI_NVS  4

#endif
