#include "mouse.h"
#include "../kernel/arch/i386/idt.h"
#include "../kernel/arch/i386/pic.h"
#include "../drivers/vga.h"

#define PS2_DATA    0x60
#define PS2_STATUS  0x64
#define PS2_CMD     0x64

#define MOUSE_BUF_SIZE 64

static MouseState current;
static MouseState event_buf[MOUSE_BUF_SIZE];
static volatile u32 evt_head;
static volatile u32 evt_tail;

static u8 packet[3];
static u8 packet_idx;

static u16 saved_char;
static i32 cursor_drawn_x = -1;
static i32 cursor_drawn_y = -1;

static void ps2_wait_input(void) {
    for (int i = 0; i < 100000; i++)
        if (!(inb(PS2_STATUS) & 0x02)) return;
}

static void ps2_wait_output(void) {
    for (int i = 0; i < 100000; i++)
        if (inb(PS2_STATUS) & 0x01) return;
}

static void ps2_write_cmd(u8 cmd) {
    ps2_wait_input();
    outb(PS2_CMD, cmd);
}

static void ps2_write_data(u8 data) {
    ps2_wait_input();
    outb(PS2_DATA, data);
}

static u8 ps2_read_data(void) {
    ps2_wait_output();
    return inb(PS2_DATA);
}

static void mouse_send(u8 cmd) {
    ps2_write_cmd(0xD4);
    ps2_write_data(cmd);
    ps2_read_data();
}

static void evt_push(MouseState *s) {
    u32 next = (evt_head + 1) % MOUSE_BUF_SIZE;
    if (next != evt_tail) {
        event_buf[evt_head] = *s;
        evt_head = next;
    }
}

static void draw_cursor(void) {
    volatile u16 *vga = (volatile u16 *)0xC00B8000;

    if (cursor_drawn_x >= 0 && cursor_drawn_y >= 0) {
        vga[cursor_drawn_y * VGA_WIDTH + cursor_drawn_x] = saved_char;
    }

    cursor_drawn_x = current.x;
    cursor_drawn_y = current.y;
    u32 off = cursor_drawn_y * VGA_WIDTH + cursor_drawn_x;
    saved_char = vga[off];

    u8 ch = saved_char & 0xFF;
    u8 attr = (saved_char >> 8) & 0xFF;
    u8 fg = attr & 0x0F;
    u8 bg = (attr >> 4) & 0x0F;
    u8 inv = (fg << 4) | bg;
    if (ch == 0 || ch == ' ') ch = ' ';
    vga[off] = (u16)ch | ((u16)inv << 8);
}

static void mouse_irq_handler(ISRContext *ctx) {
    (void)ctx;

    u8 status = inb(PS2_STATUS);
    if (!(status & 0x20)) return;

    u8 byte = inb(PS2_DATA);

    if (packet_idx == 0 && !(byte & 0x08)) return;

    packet[packet_idx++] = byte;
    if (packet_idx < 3) return;
    packet_idx = 0;

    current.left   = (packet[0] & 0x01) != 0;
    current.right  = (packet[0] & 0x02) != 0;
    current.middle = (packet[0] & 0x04) != 0;

    i32 dx = (i32)packet[1] - ((packet[0] & 0x10) ? 256 : 0);
    i32 dy = (i32)packet[2] - ((packet[0] & 0x20) ? 256 : 0);

    current.x += dx / 8;
    current.y -= dy / 8;

    if (current.x < 0) current.x = 0;
    if (current.x >= VGA_WIDTH) current.x = VGA_WIDTH - 1;
    if (current.y < 0) current.y = 0;
    if (current.y >= VGA_HEIGHT) current.y = VGA_HEIGHT - 1;

    draw_cursor();
    evt_push(&current);
}

void mouse_init(void) {
    current.x = VGA_WIDTH / 2;
    current.y = VGA_HEIGHT / 2;
    current.left = false;
    current.right = false;
    current.middle = false;
    packet_idx = 0;
    evt_head = 0;
    evt_tail = 0;

    ps2_write_cmd(0xA8);

    ps2_write_cmd(0x20);
    u8 config = ps2_read_data();
    config |= 0x02;
    config &= ~0x20;
    ps2_write_cmd(0x60);
    ps2_write_data(config);

    mouse_send(0xFF);
    ps2_read_data();
    ps2_read_data();

    mouse_send(0xF6);
    mouse_send(0xF4);

    irq_register(12, mouse_irq_handler);
    pic_clear_mask(12);
    pic_clear_mask(2);

    draw_cursor();
}

MouseState mouse_get_state(void) {
    return current;
}

bool mouse_has_event(void) {
    return evt_head != evt_tail;
}

MouseState mouse_poll_event(void) {
    while (evt_head == evt_tail)
        __asm__ volatile("hlt");

    MouseState s = event_buf[evt_tail];
    evt_tail = (evt_tail + 1) % MOUSE_BUF_SIZE;
    return s;
}
