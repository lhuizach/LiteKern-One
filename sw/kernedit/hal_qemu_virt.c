#include "hal.h"
/* QEMU "virt" machine (from QEMU's hw/riscv/virt.c): NS16550 serial port at 0x10000000, "test finisher" at 0x100000. */
#define UART_BASE   0x10000000u
#define UART_THR    0   /* transmit holding register (write) / receive buffer (read) */
#define UART_LSR    5   /* line status: bit 0 = byte received, bit 5 = ready to send */
#define FINISHER    0x00100000u
#define FINISHER_PASS 0x5555u

static inline volatile u8 *uart(int reg) { return (volatile u8 *)(UART_BASE + (u32)reg); }

void hal_uart_putc(char c) {
    while (!(*uart(UART_LSR) & 0x20)) { }
    *uart(UART_THR) = (u8)c;
}
bool hal_uart_has_key(void) { return (*uart(UART_LSR) & 0x01) != 0; }
u8 hal_uart_getc(void) {
    while (!hal_uart_has_key()) { }
    return *uart(UART_THR);
}
void hal_exit(void) {
    *(volatile u32 *)FINISHER = FINISHER_PASS;
    for (;;) { }
}
