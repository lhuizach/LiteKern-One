#ifndef IDT_H
#define IDT_H

#include "../../kernel.h"

typedef struct {
    u64 rip;
    u64 cs;
    u64 rflags;
    u64 rsp;
    u64 ss;
} __attribute__((packed)) InterruptFrame;

typedef struct {
    InterruptFrame *frame;
    u64 vector;
    u64 error_code;
} ISRContext;

typedef void (*IRQHandler)(ISRContext *ctx);

void idt_init(void);
void irq_register(u8 irq, IRQHandler handler);

void kprintf(const char *fmt, ...);

#endif
