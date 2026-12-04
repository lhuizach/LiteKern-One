#ifndef IDT_H
#define IDT_H

#include "../../kernel.h"

typedef struct {
    u32 eip;
    u32 cs;
    u32 eflags;
    u32 esp;
    u32 ss;
} __attribute__((packed)) InterruptFrame;

typedef struct {
    InterruptFrame *frame;
    u32 vector;
    u32 error_code;
} ISRContext;

typedef void (*IRQHandler)(ISRContext *ctx);

void idt_init(void);
void irq_register(u8 irq, IRQHandler handler);

void kprintf(const char *fmt, ...);

#endif
