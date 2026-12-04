#ifndef KE_HAL_H
#define KE_HAL_H
#include "types.h"
/* Everything that touches hardware lives behind these four functions.
   hal_qemu_virt.c is for QEMU's "virt" machine. KernCore will get its own file (milestone 5/6). */
void hal_uart_putc(char c);
bool hal_uart_has_key(void);
u8   hal_uart_getc(void);      /* waits until a byte arrives */
void hal_exit(void);           /* stop the machine (QEMU: power off) */
#endif
