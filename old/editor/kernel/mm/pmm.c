#include "pmm.h"
#include "../../lib/string.h"

#define BITMAP_MAX_FRAMES (256 * 1024 * 1024 / PAGE_SIZE)
#define BITMAP_SIZE       (BITMAP_MAX_FRAMES / 8)

static u8 bitmap[BITMAP_SIZE];
static u32 total_frames;
static u32 used_frames;

static inline void bmp_set(u32 frame) {
    bitmap[frame / 8] |= (1 << (frame % 8));
}

static inline void bmp_clear(u32 frame) {
    bitmap[frame / 8] &= ~(1 << (frame % 8));
}

static inline bool bmp_test(u32 frame) {
    return bitmap[frame / 8] & (1 << (frame % 8));
}

void pmm_init(E820Entry *map, u32 count) {
    memset(bitmap, 0xFF, BITMAP_SIZE);
    total_frames = 0;
    used_frames = BITMAP_MAX_FRAMES;

    for (u32 i = 0; i < count; i++) {
        if (map[i].type != E820_USABLE)
            continue;

        u64 base = map[i].base;
        u64 end  = base + map[i].length;

        if (end > 0xFFFFFFFF)
            end = 0xFFFFFFFF;

        if (base & (PAGE_SIZE - 1))
            base = (base + PAGE_SIZE - 1) & ~((u64)PAGE_SIZE - 1);

        for (u64 addr = base; addr + PAGE_SIZE <= end && addr / PAGE_SIZE < BITMAP_MAX_FRAMES; addr += PAGE_SIZE) {
            u32 frame = (u32)(addr / PAGE_SIZE);
            if (bmp_test(frame)) {
                bmp_clear(frame);
                used_frames--;
                total_frames++;
            }
        }
    }

    for (u32 f = 0; f < (0x200000 / PAGE_SIZE); f++) {
        if (!bmp_test(f)) {
            bmp_set(f);
            used_frames++;
        }
    }

    for (u32 f = 0x100000 / PAGE_SIZE; f < 0x200000 / PAGE_SIZE; f++) {
        if (!bmp_test(f)) {
            bmp_set(f);
            used_frames++;
        }
    }
}

u32 pmm_alloc_frame(void) {
    for (u32 i = 0; i < BITMAP_MAX_FRAMES; i++) {
        if (!bmp_test(i)) {
            bmp_set(i);
            used_frames++;
            return i * PAGE_SIZE;
        }
    }
    return 0;
}

void pmm_free_frame(u32 addr) {
    u32 frame = addr / PAGE_SIZE;
    if (frame < BITMAP_MAX_FRAMES && bmp_test(frame)) {
        bmp_clear(frame);
        used_frames--;
    }
}

u32 pmm_total_memory(void) {
    return total_frames * PAGE_SIZE;
}

u32 pmm_free_memory(void) {
    return (total_frames - used_frames) * PAGE_SIZE;
}
