#include "fat32.h"
#include "../lib/string.h"

static bool update_dir_entry_size(u32 dir_cluster, const char *name, u32 new_size) {
    FAT32Info *fi = fat32_get_info();
    u32 cluster_size = fi->sectors_per_cluster * fi->bytes_per_sector;
    u8 buf[4096];

    u32 cluster = dir_cluster;
    while (cluster < FAT32_EOC) {
        if (!fat32_read_cluster(cluster, buf))
            return false;

        u32 count = cluster_size / sizeof(FAT32DirEntry);
        FAT32DirEntry *de = (FAT32DirEntry *)buf;

        for (u32 i = 0; i < count; i++) {
            if (de[i].name[0] == 0x00) return false;
            if (de[i].name[0] == 0xE5) continue;

            // Simple name match via fat32_find_entry equivalent
            FAT32DirEntry found;
            if (fat32_find_entry(dir_cluster, name, &found)) {
                // Re-read cluster and update
                u32 c2 = dir_cluster;
                while (c2 < FAT32_EOC) {
                    if (!fat32_read_cluster(c2, buf))
                        return false;

                    FAT32DirEntry *entries = (FAT32DirEntry *)buf;
                    for (u32 j = 0; j < count; j++) {
                        if (memcmp(entries[j].name, found.name, 11) == 0) {
                            entries[j].file_size = new_size;
                            return fat32_write_cluster(c2, buf);
                        }
                    }
                    c2 = fat32_read_fat_entry(c2);
                }
            }
            return false;
        }
        cluster = fat32_read_fat_entry(cluster);
    }
    return false;
}

bool fat32_write_file(u32 dir_cluster, const char *name, const void *buf, u32 len) {
    FAT32Info *fi = fat32_get_info();
    u32 cluster_size = fi->sectors_per_cluster * fi->bytes_per_sector;

    // Find or create the file entry
    FAT32DirEntry entry;
    if (!fat32_find_entry(dir_cluster, name, &entry)) {
        if (!fat32_create_entry(dir_cluster, name, FAT32_ATTR_ARCHIVE, &entry))
            return false;
    }

    u32 cluster = (u32)entry.cluster_lo | ((u32)entry.cluster_hi << 16);
    const u8 *src = (const u8 *)buf;
    u32 written = 0;
    u8 cluster_data[4096];

    while (written < len) {
        if (cluster == 0 || cluster >= FAT32_EOC) {
            u32 new_cluster = fat32_alloc_cluster();
            if (new_cluster == 0) return false;

            if (cluster != 0 && cluster < FAT32_EOC) {
                // Should not happen in this branch, but safety
                fat32_write_fat_entry(cluster, new_cluster);
            }
            cluster = new_cluster;
        }

        u32 chunk = cluster_size;
        if (written + chunk > len)
            chunk = len - written;

        memset(cluster_data, 0, cluster_size);
        memcpy(cluster_data, src + written, chunk);

        if (!fat32_write_cluster(cluster, cluster_data))
            return false;

        written += chunk;

        if (written < len) {
            u32 next = fat32_read_fat_entry(cluster);
            if (next >= FAT32_EOC) {
                u32 new_cluster = fat32_alloc_cluster();
                if (new_cluster == 0) return false;
                fat32_write_fat_entry(cluster, new_cluster);
                next = new_cluster;
            }
            cluster = next;
        }
    }

    // Mark end of chain
    fat32_write_fat_entry(cluster, 0x0FFFFFFF);

    // Update file size in directory
    update_dir_entry_size(dir_cluster, name, len);

    return true;
}
