#include "vga.h"
#include "../lib/string.h"

#define VGA_ADDR 0xC00B8000U

static volatile u16 *vga_buffer;
static int cursor_x, cursor_y;
static u8 current_color;

static u8 make_color(u8 fg, u8 bg) {
    return fg | (bg << 4);
}

static u16 make_entry(char c, u8 color) {
    return (u16)c | ((u16)color << 8);
}

static void update_hw_cursor(void) {
    u16 pos = cursor_y * VGA_WIDTH + cursor_x;
    outb(0x3D4, 14);
    outb(0x3D5, (pos >> 8) & 0xFF);
    outb(0x3D4, 15);
    outb(0x3D5, pos & 0xFF);
}

static void scroll_up(void) {
    memmove((void *)vga_buffer,
            (const void *)(vga_buffer + VGA_WIDTH),
            VGA_WIDTH * (VGA_HEIGHT - 1) * 2);

    for (int x = 0; x < VGA_WIDTH; x++)
        vga_buffer[(VGA_HEIGHT - 1) * VGA_WIDTH + x] = make_entry(' ', current_color);

    cursor_y = VGA_HEIGHT - 1;
}

void vga_init(void) {
    vga_buffer = (volatile u16 *)VGA_ADDR;
    current_color = make_color(VGA_LGRAY, VGA_BLACK);
    cursor_x = 0;
    cursor_y = 0;
}

void vga_clear(void) {
    for (int i = 0; i < VGA_WIDTH * VGA_HEIGHT; i++)
        vga_buffer[i] = make_entry(' ', current_color);
    cursor_x = 0;
    cursor_y = 0;
    update_hw_cursor();
}

void vga_putchar(char c) {
    if (c == '\n') {
        cursor_x = 0;
        cursor_y++;
    } else if (c == '\r') {
        cursor_x = 0;
    } else if (c == '\t') {
        cursor_x = (cursor_x + 8) & ~7;
    } else if (c == '\b') {
        if (cursor_x > 0) {
            cursor_x--;
            vga_buffer[cursor_y * VGA_WIDTH + cursor_x] = make_entry(' ', current_color);
        }
    } else {
        vga_buffer[cursor_y * VGA_WIDTH + cursor_x] = make_entry(c, current_color);
        cursor_x++;
    }

    if (cursor_x >= VGA_WIDTH) {
        cursor_x = 0;
        cursor_y++;
    }
    if (cursor_y >= VGA_HEIGHT)
        scroll_up();

    update_hw_cursor();
}

void vga_puts(const char *s) {
    while (*s)
        vga_putchar(*s++);
}

void vga_set_color(u8 fg, u8 bg) {
    current_color = make_color(fg, bg);
}

void vga_set_cursor(int x, int y) {
    cursor_x = x;
    cursor_y = y;
    update_hw_cursor();
}

int vga_get_cursor_x(void) { return cursor_x; }
int vga_get_cursor_y(void) { return cursor_y; }

void vga_put_at(char c, u8 color, int x, int y) {
    vga_buffer[y * VGA_WIDTH + x] = make_entry(c, color);
}
