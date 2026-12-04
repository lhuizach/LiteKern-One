#ifndef PMM_H
#define PMM_H

#include "../kernel.h"

#define PAGE_SIZE 4096

void  pmm_init(E820Entry *map, u32 count);
u32   pmm_alloc_frame(void);
void  pmm_free_frame(u32 addr);
u32   pmm_total_memory(void);
u32   pmm_free_memory(void);

#endif
