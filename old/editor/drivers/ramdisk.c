#include "ramdisk.h"
#include "../kernel/mm/vmm.h"
#include "../lib/string.h"

static u8  *rd_base;
static u32  rd_sectors;
static u32  rd_part_lba;

void ramdisk_init(u32 phys_addr, u32 sectors, u32 partition_lba) {
    rd_base     = (u8 *)phys_to_virt(phys_addr);
    rd_sectors  = sectors;
    rd_part_lba = partition_lba;
}

bool ramdisk_read_sectors(u32 lba, u8 count, void *buf) {
    u32 offset = lba - rd_part_lba;
    if (offset + count > rd_sectors)
        return false;
    memcpy(buf, rd_base + (u32)offset * 512, (u32)count * 512);
    return true;
}

bool ramdisk_write_sectors(u32 lba, u8 count, const void *buf) {
    u32 offset = lba - rd_part_lba;
    if (offset + count > rd_sectors)
        return false;
    memcpy(rd_base + (u32)offset * 512, buf, (u32)count * 512);
    return true;
}
