#include "fat32.h"
#include "../drivers/ramdisk.h"
#include "../lib/string.h"

typedef struct {
    u8  jmp[3];
    u8  oem[8];
    u16 bytes_per_sector;
    u8  sectors_per_cluster;
    u16 reserved_sectors;
    u8  fat_count;
    u16 root_entry_count;
    u16 total_sectors_16;
    u8  media_type;
    u16 fat_size_16;
    u16 sectors_per_track;
    u16 num_heads;
    u32 hidden_sectors;
    u32 total_sectors_32;
    u32 fat_size_32;
    u16 ext_flags;
    u16 fs_version;
    u32 root_cluster;
    u16 fs_info;
    u16 backup_boot;
    u8  reserved[12];
    u8  drive_number;
    u8  reserved1;
    u8  boot_sig;
    u32 volume_serial;
    u8  volume_label[11];
    u8  fs_type[8];
} __attribute__((packed)) FAT32BPB;

static FAT32Info info;
static u8 sector_buf[512];

// Temporary buffer for one cluster (max 4 sectors * 512 = 2048 bytes)
// For larger clusters, caller must provide buffer
static u8 cluster_buf[4096];

bool fat32_init(u32 partition_lba) {
    info.partition_lba = partition_lba;

    if (!ramdisk_read_sectors(partition_lba, 1, sector_buf))
        return false;

    FAT32BPB *bpb = (FAT32BPB *)sector_buf;

    if (bpb->bytes_per_sector != 512)
        return false;

    info.bytes_per_sector    = bpb->bytes_per_sector;
    info.sectors_per_cluster = bpb->sectors_per_cluster;
    info.fat_size_sectors    = bpb->fat_size_32;
    info.root_cluster        = bpb->root_cluster;
    info.total_sectors       = bpb->total_sectors_32;

    info.fat_start_lba  = partition_lba + bpb->reserved_sectors;
    info.data_start_lba = info.fat_start_lba + (bpb->fat_count * bpb->fat_size_32);

    return true;
}

FAT32Info *fat32_get_info(void) {
    return &info;
}

u32 fat32_cluster_to_lba(u32 cluster) {
    return info.data_start_lba + (cluster - 2) * info.sectors_per_cluster;
}

u32 fat32_read_fat_entry(u32 cluster) {
    u32 fat_offset = cluster * 4;
    u32 fat_sector = info.fat_start_lba + (fat_offset / 512);
    u32 entry_offset = fat_offset % 512;

    if (!ramdisk_read_sectors(fat_sector, 1, sector_buf))
        return FAT32_BAD;

    u32 val = *(u32 *)(sector_buf + entry_offset);
    return val & 0x0FFFFFFF;
}

bool fat32_write_fat_entry(u32 cluster, u32 value) {
    u32 fat_offset = cluster * 4;
    u32 fat_sector = info.fat_start_lba + (fat_offset / 512);
    u32 entry_offset = fat_offset % 512;

    if (!ramdisk_read_sectors(fat_sector, 1, sector_buf))
        return false;

    u32 *entry = (u32 *)(sector_buf + entry_offset);
    *entry = (*entry & 0xF0000000) | (value & 0x0FFFFFFF);

    return ramdisk_write_sectors(fat_sector, 1, sector_buf);
}

u32 fat32_alloc_cluster(void) {
    // Scan FAT for a free cluster
    for (u32 c = 2; c < info.total_sectors / info.sectors_per_cluster + 2; c++) {
        u32 val = fat32_read_fat_entry(c);
        if (val == FAT32_FREE) {
            fat32_write_fat_entry(c, 0x0FFFFFFF); // end of chain
            // Zero the cluster
            memset(cluster_buf, 0, info.sectors_per_cluster * 512);
            fat32_write_cluster(c, cluster_buf);
            return c;
        }
    }
    return 0;
}

bool fat32_read_cluster(u32 cluster, void *buf) {
    u32 lba = fat32_cluster_to_lba(cluster);
    return ramdisk_read_sectors(lba, (u8)info.sectors_per_cluster, buf);
}

bool fat32_write_cluster(u32 cluster, const void *buf) {
    u32 lba = fat32_cluster_to_lba(cluster);
    return ramdisk_write_sectors(lba, (u8)info.sectors_per_cluster, buf);
}
