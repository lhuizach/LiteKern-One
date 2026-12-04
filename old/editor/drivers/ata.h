#ifndef ATA_H
#define ATA_H

#include "../kernel/kernel.h"

bool ata_init(void);
bool ata_read_sectors(u32 lba, u8 count, void *buf);
bool ata_write_sectors(u32 lba, u8 count, const void *buf);

#endif
