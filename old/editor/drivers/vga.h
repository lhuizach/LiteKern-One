#ifndef VGA_H
#define VGA_H

#include "../kernel/kernel.h"

#define VGA_WIDTH  80
#define VGA_HEIGHT 25

enum VGAColor {
    VGA_BLACK   = 0,  VGA_BLUE      = 1,  VGA_GREEN   = 2,  VGA_CYAN    = 3,
    VGA_RED     = 4,  VGA_MAGENTA   = 5,  VGA_BROWN   = 6,  VGA_LGRAY   = 7,
    VGA_DGRAY   = 8,  VGA_LBLUE    = 9,  VGA_LGREEN  = 10, VGA_LCYAN   = 11,
    VGA_LRED    = 12, VGA_LMAGENTA = 13, VGA_YELLOW  = 14, VGA_WHITE   = 15,
};

void vga_init(void);
void vga_clear(void);
void vga_putchar(char c);
void vga_puts(const char *s);
void vga_set_color(u8 fg, u8 bg);
void vga_set_cursor(int x, int y);
int  vga_get_cursor_x(void);
int  vga_get_cursor_y(void);
void vga_put_at(char c, u8 color, int x, int y);

#endif
