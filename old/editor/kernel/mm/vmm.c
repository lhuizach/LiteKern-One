#include "vmm.h"
#include "pmm.h"
#include "../../lib/string.h"

static u32 *page_directory;

static u32 *vmm_get_or_create_table(u32 *dir, u32 index, u32 flags) {
    if (!(dir[index] & VMM_PRESENT)) {
        u32 frame = pmm_alloc_frame();
        memset((void *)phys_to_virt(frame), 0, PAGE_SIZE);
        dir[index] = frame | flags;
    }
    return (u32 *)phys_to_virt(dir[index] & 0xFFFFF000U);
}

void vmm_init(void) {
    u32 cr3;
    __asm__ volatile("mov %%cr3, %0" : "=r"(cr3));
    page_directory = (u32 *)phys_to_virt(cr3 & 0xFFFFF000U);
}

void vmm_map_page(u32 virt, u32 phys, u32 flags) {
    u32 pd_idx = (virt >> 22) & 0x3FF;
    u32 pt_idx = (virt >> 12) & 0x3FF;

    u32 *pt = vmm_get_or_create_table(page_directory, pd_idx, VMM_PRESENT | VMM_WRITE);
    pt[pt_idx] = (phys & 0xFFFFF000U) | flags;

    __asm__ volatile("invlpg (%0)" :: "r"(virt) : "memory");
}

void vmm_unmap_page(u32 virt) {
    u32 pd_idx = (virt >> 22) & 0x3FF;
    u32 pt_idx = (virt >> 12) & 0x3FF;

    if (!(page_directory[pd_idx] & VMM_PRESENT)) return;
    u32 *pt = (u32 *)phys_to_virt(page_directory[pd_idx] & 0xFFFFF000U);

    pt[pt_idx] = 0;
    __asm__ volatile("invlpg (%0)" :: "r"(virt) : "memory");
}

u32 vmm_get_phys(u32 virt) {
    u32 pd_idx = (virt >> 22) & 0x3FF;
    u32 pt_idx = (virt >> 12) & 0x3FF;

    if (!(page_directory[pd_idx] & VMM_PRESENT)) return 0;

    if (page_directory[pd_idx] & VMM_HUGE)
        return (page_directory[pd_idx] & 0xFFC00000U) + (virt & 0x3FFFFF);

    u32 *pt = (u32 *)phys_to_virt(page_directory[pd_idx] & 0xFFFFF000U);

    if (!(pt[pt_idx] & VMM_PRESENT)) return 0;
    return (pt[pt_idx] & 0xFFFFF000U) + (virt & 0xFFF);
}
