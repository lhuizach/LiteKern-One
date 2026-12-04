#ifndef KE_FS_RAM_H
#define KE_FS_RAM_H
#include "types.h"
/* A tiny in-memory "disk": a few named files that live in RAM (they are gone after a reset).
   This replaces the old FAT32 code. A real filesystem can later be put behind the same two functions. */
#define FS_FILES    8
#define FS_NAME_MAX 31

void fs_init(void);                                               /* creates a welcome file, readme.txt */
bool fs_save(const char *name, const char *data, u32 len);        /* false if the name is bad or the store is full */
int  fs_load(const char *name, char *out, u32 max);               /* number of bytes, or -1 if there is no such file */
#endif
