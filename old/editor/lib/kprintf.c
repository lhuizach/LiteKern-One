#include "string.h"
#include "../drivers/vga.h"

static void kprint_int(i32 val) {
    char buf[12];
    itoa(val, buf, 10);
    vga_puts(buf);
}

static void kprint_uint(u32 val, int base) {
    char buf[33];
    utoa(val, buf, base);
    vga_puts(buf);
}

void kprintf(const char *fmt, ...) {
    __builtin_va_list args;
    __builtin_va_start(args, fmt);

    for (int i = 0; fmt[i]; i++) {
        if (fmt[i] != '%') {
            vga_putchar(fmt[i]);
            continue;
        }

        i++;
        switch (fmt[i]) {
        case 'd':
        case 'i':
            kprint_int(__builtin_va_arg(args, i32));
            break;
        case 'u':
            kprint_uint(__builtin_va_arg(args, u32), 10);
            break;
        case 'x':
            kprint_uint(__builtin_va_arg(args, u32), 16);
            break;
        case 'p':
            vga_puts("0x");
            kprint_uint(__builtin_va_arg(args, u32), 16);
            break;
        case 's': {
            const char *s = __builtin_va_arg(args, const char *);
            vga_puts(s ? s : "(null)");
            break;
        }
        case 'c':
            vga_putchar((char)__builtin_va_arg(args, int));
            break;
        case '%':
            vga_putchar('%');
            break;
        default:
            vga_putchar('%');
            vga_putchar(fmt[i]);
            break;
        }
    }

    __builtin_va_end(args);
}
