#include "fat32.h"
#include "../lib/string.h"

i32 fat32_read_file(FAT32DirEntry *entry, void *buf, u32 len) {
    FAT32Info *fi = fat32_get_info();
    u32 cluster_size = fi->sectors_per_cluster * fi->bytes_per_sector;
    u8 cluster_data[4096];

    u32 cluster = (u32)entry->cluster_lo | ((u32)entry->cluster_hi << 16);
    u32 file_size = entry->file_size;
    u32 to_read = (len < file_size) ? len : file_size;
    u32 total_read = 0;
    u8 *dst = (u8 *)buf;

    while (total_read < to_read && cluster < FAT32_EOC) {
        if (!fat32_read_cluster(cluster, cluster_data))
            return -1;

        u32 chunk = cluster_size;
        if (total_read + chunk > to_read)
            chunk = to_read - total_read;

        memcpy(dst + total_read, cluster_data, chunk);
        total_read += chunk;

        cluster = fat32_read_fat_entry(cluster);
    }

    return (i32)total_read;
}
