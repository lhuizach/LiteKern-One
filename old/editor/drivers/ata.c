#include "ata.h"

#define ATA_DATA     0x1F0
#define ATA_ERROR    0x1F1
#define ATA_SECCOUNT 0x1F2
#define ATA_LBA_LO   0x1F3
#define ATA_LBA_MID  0x1F4
#define ATA_LBA_HI   0x1F5
#define ATA_DRIVE    0x1F6
#define ATA_STATUS   0x1F7
#define ATA_COMMAND  0x1F7

#define ATA_SR_BSY   0x80
#define ATA_SR_DRDY  0x40
#define ATA_SR_DRQ   0x08
#define ATA_SR_ERR   0x01

#define ATA_CMD_READ   0x20
#define ATA_CMD_WRITE  0x30
#define ATA_CMD_IDENT  0xEC
#define ATA_CMD_FLUSH  0xE7

static bool ata_wait_ready(void) {
    for (int i = 0; i < 100000; i++) {
        u8 status = inb(ATA_STATUS);
        if (!(status & ATA_SR_BSY) && (status & ATA_SR_DRDY))
            return true;
    }
    return false;
}

static bool ata_wait_drq(void) {
    for (int i = 0; i < 100000; i++) {
        u8 status = inb(ATA_STATUS);
        if (status & ATA_SR_ERR) return false;
        if (!(status & ATA_SR_BSY) && (status & ATA_SR_DRQ))
            return true;
    }
    return false;
}

static void ata_400ns_delay(void) {
    inb(0x3F6); inb(0x3F6); inb(0x3F6); inb(0x3F6);
}

bool ata_init(void) {
    // Select master drive
    outb(ATA_DRIVE, 0xA0);
    ata_400ns_delay();

    outb(ATA_SECCOUNT, 0);
    outb(ATA_LBA_LO, 0);
    outb(ATA_LBA_MID, 0);
    outb(ATA_LBA_HI, 0);
    outb(ATA_COMMAND, ATA_CMD_IDENT);
    ata_400ns_delay();

    u8 status = inb(ATA_STATUS);
    if (status == 0) return false; // no drive

    // Wait for BSY to clear
    while (inb(ATA_STATUS) & ATA_SR_BSY);

    // Check for ATAPI (not ATA)
    if (inb(ATA_LBA_MID) || inb(ATA_LBA_HI))
        return false;

    if (!ata_wait_drq()) return false;

    // Read and discard IDENTIFY data
    for (int i = 0; i < 256; i++)
        inw(ATA_DATA);

    return true;
}

bool ata_read_sectors(u32 lba, u8 count, void *buf) {
    if (!ata_wait_ready()) return false;

    outb(ATA_DRIVE, 0xE0 | ((lba >> 24) & 0x0F));
    outb(ATA_SECCOUNT, count);
    outb(ATA_LBA_LO, lba & 0xFF);
    outb(ATA_LBA_MID, (lba >> 8) & 0xFF);
    outb(ATA_LBA_HI, (lba >> 16) & 0xFF);
    outb(ATA_COMMAND, ATA_CMD_READ);

    u16 *p = (u16 *)buf;
    for (u8 s = 0; s < count; s++) {
        ata_400ns_delay();
        if (!ata_wait_drq()) return false;
        for (int i = 0; i < 256; i++)
            p[i] = inw(ATA_DATA);
        p += 256;
    }
    return true;
}

bool ata_write_sectors(u32 lba, u8 count, const void *buf) {
    if (!ata_wait_ready()) return false;

    outb(ATA_DRIVE, 0xE0 | ((lba >> 24) & 0x0F));
    outb(ATA_SECCOUNT, count);
    outb(ATA_LBA_LO, lba & 0xFF);
    outb(ATA_LBA_MID, (lba >> 8) & 0xFF);
    outb(ATA_LBA_HI, (lba >> 16) & 0xFF);
    outb(ATA_COMMAND, ATA_CMD_WRITE);

    const u16 *p = (const u16 *)buf;
    for (u8 s = 0; s < count; s++) {
        ata_400ns_delay();
        if (!ata_wait_drq()) return false;
        for (int i = 0; i < 256; i++)
            outw(ATA_DATA, p[i]);
        p += 256;
    }

    // Flush cache
    outb(ATA_COMMAND, ATA_CMD_FLUSH);
    ata_wait_ready();
    return true;
}
