#include "pit.h"
#include "../kernel/arch/i386/idt.h"
#include "../kernel/arch/i386/pic.h"

#define PIT_FREQ     1193182
#define PIT_TARGET   100       // 100 Hz = 10ms per tick
#define PIT_DIVISOR  (PIT_FREQ / PIT_TARGET)

#define PIT_CMD  0x43
#define PIT_CH0  0x40

static volatile u32 ticks;

static void pit_irq_handler(ISRContext *ctx) {
    (void)ctx;
    ticks++;
}

void pit_init(void) {
    ticks = 0;

    // Channel 0, lo/hi byte, rate generator (mode 2)
    outb(PIT_CMD, 0x34);
    outb(PIT_CH0, (u8)(PIT_DIVISOR & 0xFF));
    outb(PIT_CH0, (u8)((PIT_DIVISOR >> 8) & 0xFF));

    irq_register(0, pit_irq_handler);
    pic_clear_mask(0);
}

u32 pit_get_ticks(void) {
    return ticks;
}

void pit_sleep_ms(u32 ms) {
    u32 target = ticks + (ms / 10);
    if (ms % 10) target++;
    while (ticks < target)
        __asm__ volatile("hlt");
}
