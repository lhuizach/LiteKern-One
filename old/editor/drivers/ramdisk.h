#ifndef RAMDISK_H
#define RAMDISK_H

#include "../kernel/kernel.h"

void ramdisk_init(u32 phys_addr, u32 sectors, u32 partition_lba);
bool ramdisk_read_sectors(u32 lba, u8 count, void *buf);
bool ramdisk_write_sectors(u32 lba, u8 count, const void *buf);

#endif
