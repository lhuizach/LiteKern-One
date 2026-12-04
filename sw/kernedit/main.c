#include "hal.h"
#include "term.h"
#include "fs_ram.h"

void editor_run(const char *filename);

void kmain(void) {
    term_init();
    fs_init();
    editor_run(0);
    term_shutdown();
    {
        const char *bye = "KernEdit exited.\r\n";
        while (*bye) hal_uart_putc(*bye++);
    }
    hal_exit();
}
