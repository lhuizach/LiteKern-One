#ifndef FAT32_H
#define FAT32_H

#include "../kernel/kernel.h"

#define FAT32_ATTR_READONLY  0x01
#define FAT32_ATTR_HIDDEN    0x02
#define FAT32_ATTR_SYSTEM    0x04
#define FAT32_ATTR_VOLUME    0x08
#define FAT32_ATTR_DIRECTORY 0x10
#define FAT32_ATTR_ARCHIVE   0x20
#define FAT32_ATTR_LFN       0x0F

#define FAT32_EOC            0x0FFFFFF8
#define FAT32_FREE           0x00000000
#define FAT32_BAD            0x0FFFFFF7

typedef struct {
    u8  name[11];
    u8  attr;
    u8  nt_reserved;
    u8  create_time_tenths;
    u16 create_time;
    u16 create_date;
    u16 access_date;
    u16 cluster_hi;
    u16 modify_time;
    u16 modify_date;
    u16 cluster_lo;
    u32 file_size;
} __attribute__((packed)) FAT32DirEntry;

typedef struct {
    u32 partition_lba;
    u32 fat_start_lba;
    u32 data_start_lba;
    u32 root_cluster;
    u32 sectors_per_cluster;
    u32 bytes_per_sector;
    u32 fat_size_sectors;
    u32 total_sectors;
} FAT32Info;

typedef struct {
    char     name[256];
    u32      cluster;
    u32      size;
    u8       attr;
    bool     valid;
} FAT32File;

bool fat32_init(u32 partition_lba);
FAT32Info *fat32_get_info(void);

// Cluster operations
u32  fat32_cluster_to_lba(u32 cluster);
u32  fat32_read_fat_entry(u32 cluster);
bool fat32_write_fat_entry(u32 cluster, u32 value);
u32  fat32_alloc_cluster(void);
bool fat32_read_cluster(u32 cluster, void *buf);
bool fat32_write_cluster(u32 cluster, const void *buf);

// Directory operations
bool fat32_list_dir(u32 dir_cluster, FAT32DirEntry *entries, u32 *count, u32 max);
bool fat32_find_entry(u32 dir_cluster, const char *name, FAT32DirEntry *out);
bool fat32_create_entry(u32 dir_cluster, const char *name, u8 attr, FAT32DirEntry *out);

// File I/O
i32  fat32_read_file(FAT32DirEntry *entry, void *buf, u32 len);
bool fat32_write_file(u32 dir_cluster, const char *name, const void *buf, u32 len);

#endif
