#ifndef VMM_H
#define VMM_H

#include "../kernel.h"

#define VMM_PRESENT  (1U << 0)
#define VMM_WRITE    (1U << 1)
#define VMM_USER     (1U << 2)
#define VMM_HUGE     (1U << 7)

#define KERNEL_VBASE 0xC0000000U

void vmm_init(void);
void vmm_map_page(u32 virt, u32 phys, u32 flags);
void vmm_unmap_page(u32 virt);
u32  vmm_get_phys(u32 virt);

static inline u32 phys_to_virt(u32 phys) { return phys + KERNEL_VBASE; }
static inline u32 virt_to_phys(u32 virt) { return virt - KERNEL_VBASE; }

#endif
