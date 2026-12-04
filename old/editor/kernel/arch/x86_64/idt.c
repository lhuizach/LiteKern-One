#include "idt.h"
#include "pic.h"

typedef struct {
    u16 offset_low;
    u16 selector;
    u8  ist;
    u8  type_attr;
    u16 offset_mid;
    u32 offset_high;
    u32 reserved;
} __attribute__((packed)) IDTEntry;

typedef struct {
    u16 limit;
    u64 base;
} __attribute__((packed)) IDTDesc;

static IDTEntry idt[256];
static IDTDesc  idt_desc;
static IRQHandler irq_handlers[16];

extern void *isr_stub_table[];

static void idt_set(int vec, u64 handler, u8 ist, u8 type_attr) {
    idt[vec].offset_low  = handler & 0xFFFF;
    idt[vec].selector    = 0x08;
    idt[vec].ist         = ist;
    idt[vec].type_attr   = type_attr;
    idt[vec].offset_mid  = (handler >> 16) & 0xFFFF;
    idt[vec].offset_high = (handler >> 32) & 0xFFFFFFFF;
    idt[vec].reserved    = 0;
}

static const char *exception_names[] = {
    "Division Error", "Debug", "NMI", "Breakpoint",
    "Overflow", "Bound Range", "Invalid Opcode", "No FPU",
    "Double Fault", "Coprocessor Overrun", "Invalid TSS", "Segment Not Present",
    "Stack Fault", "General Protection", "Page Fault", "Reserved",
    "x87 FP Exception", "Alignment Check", "Machine Check", "SIMD FP Exception",
    "Virtualization", "Control Protection", "Reserved", "Reserved",
    "Reserved", "Reserved", "Reserved", "Reserved",
    "Hypervisor Injection", "VMM Communication", "Security Exception", "Reserved"
};

void isr_handler(u64 vector, u64 error_code, InterruptFrame *frame) {
    if (vector < 32) {
        kprintf("\n!!! EXCEPTION %d: %s\n", (int)vector, exception_names[vector]);
        kprintf("    Error code: 0x%x\n", error_code);
        kprintf("    RIP: 0x%x\n", frame->rip);
        kprintf("    CS:  0x%x\n", frame->cs);
        kprintf("    RSP: 0x%x\n", frame->rsp);
        hang();
    }

    if (vector >= 32 && vector < 48) {
        u8 irq = (u8)(vector - 32);
        if (irq_handlers[irq])  {
            ISRContext ctx = { .frame = frame, .vector = vector, .error_code = error_code };
            irq_handlers[irq](&ctx);
        }
        pic_send_eoi(irq);
    }
}

void idt_init(void) {
    for (int i = 0; i < 256; i++)
        idt_set(i, (u64)isr_stub_table[i], 0, 0x8E);

    idt_desc.limit = sizeof(idt) - 1;
    idt_desc.base  = (u64)&idt;

    __asm__ volatile("lidt %0" :: "m"(idt_desc));
}

void irq_register(u8 irq, IRQHandler handler) {
    irq_handlers[irq] = handler;
}
