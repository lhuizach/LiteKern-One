#include "fat32.h"
#include "../lib/string.h"

// Convert a normal filename to FAT32 8.3 format (uppercase, space-padded)
static void name_to_8dot3(const char *name, u8 *out) {
    memset(out, ' ', 11);
    int i = 0, j = 0;

    // Find the dot
    const char *dot = strchr(name, '.');

    // Copy name part (up to 8 chars)
    while (name[i] && &name[i] != dot && j < 8) {
        out[j++] = toupper_c(name[i]);
        i++;
    }

    // Copy extension (up to 3 chars)
    if (dot) {
        dot++;
        j = 8;
        while (*dot && j < 11) {
            out[j++] = toupper_c(*dot);
            dot++;
        }
    }
}

// Compare an 8.3 name with a normal filename (case insensitive)
static bool match_8dot3(const u8 *entry_name, const char *search) {
    u8 converted[11];
    name_to_8dot3(search, converted);
    return memcmp(entry_name, converted, 11) == 0;
}

bool fat32_list_dir(u32 dir_cluster, FAT32DirEntry *entries, u32 *count, u32 max) {
    FAT32Info *fi = fat32_get_info();
    u32 cluster_size = fi->sectors_per_cluster * fi->bytes_per_sector;
    u8 buf[4096];
    *count = 0;

    u32 cluster = dir_cluster;
    while (cluster < FAT32_EOC && *count < max) {
        if (!fat32_read_cluster(cluster, buf))
            return false;

        u32 entries_per_cluster = cluster_size / sizeof(FAT32DirEntry);
        FAT32DirEntry *de = (FAT32DirEntry *)buf;

        for (u32 i = 0; i < entries_per_cluster && *count < max; i++) {
            if (de[i].name[0] == 0x00) return true;  // no more entries
            if (de[i].name[0] == 0xE5) continue;     // deleted
            if (de[i].attr == FAT32_ATTR_LFN) continue; // skip LFN entries

            entries[*count] = de[i];
            (*count)++;
        }

        cluster = fat32_read_fat_entry(cluster);
    }
    return true;
}

bool fat32_find_entry(u32 dir_cluster, const char *name, FAT32DirEntry *out) {
    FAT32Info *fi = fat32_get_info();
    u32 cluster_size = fi->sectors_per_cluster * fi->bytes_per_sector;
    u8 buf[4096];

    u32 cluster = dir_cluster;
    while (cluster < FAT32_EOC) {
        if (!fat32_read_cluster(cluster, buf))
            return false;

        u32 entries_per_cluster = cluster_size / sizeof(FAT32DirEntry);
        FAT32DirEntry *de = (FAT32DirEntry *)buf;

        for (u32 i = 0; i < entries_per_cluster; i++) {
            if (de[i].name[0] == 0x00) return false;
            if (de[i].name[0] == 0xE5) continue;
            if (de[i].attr == FAT32_ATTR_LFN) continue;

            if (match_8dot3(de[i].name, name)) {
                *out = de[i];
                return true;
            }
        }

        cluster = fat32_read_fat_entry(cluster);
    }
    return false;
}

bool fat32_create_entry(u32 dir_cluster, const char *name, u8 attr, FAT32DirEntry *out) {
    FAT32Info *fi = fat32_get_info();
    u32 cluster_size = fi->sectors_per_cluster * fi->bytes_per_sector;
    u8 buf[4096];

    u32 cluster = dir_cluster;
    while (cluster < FAT32_EOC) {
        if (!fat32_read_cluster(cluster, buf))
            return false;

        u32 entries_per_cluster = cluster_size / sizeof(FAT32DirEntry);
        FAT32DirEntry *de = (FAT32DirEntry *)buf;

        for (u32 i = 0; i < entries_per_cluster; i++) {
            if (de[i].name[0] == 0x00 || de[i].name[0] == 0xE5) {
                memset(&de[i], 0, sizeof(FAT32DirEntry));
                name_to_8dot3(name, de[i].name);
                de[i].attr = attr;

                // Allocate first cluster for the new file
                u32 new_cluster = fat32_alloc_cluster();
                if (new_cluster == 0) return false;

                de[i].cluster_lo = new_cluster & 0xFFFF;
                de[i].cluster_hi = (new_cluster >> 16) & 0xFFFF;
                de[i].file_size = 0;

                if (!fat32_write_cluster(cluster, buf))
                    return false;

                *out = de[i];
                return true;
            }
        }

        u32 next = fat32_read_fat_entry(cluster);
        if (next >= FAT32_EOC) {
            // Extend directory with a new cluster
            u32 new_cluster = fat32_alloc_cluster();
            if (new_cluster == 0) return false;
            fat32_write_fat_entry(cluster, new_cluster);
            next = new_cluster;
        }
        cluster = next;
    }
    return false;
}
