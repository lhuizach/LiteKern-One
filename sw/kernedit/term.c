#include "term.h"
#include "hal.h"
#include "str.h"

static char cell_ch[SCREEN_H][SCREEN_W];       /* what we want on screen */
static u8   cell_at[SCREEN_H][SCREEN_W];
static char sent_ch[SCREEN_H][SCREEN_W];       /* what the terminal currently shows */
static u8   sent_at[SCREEN_H][SCREEN_W];
static int  want_x, want_y;
static int  term_x = -1, term_y = -1;          /* where the terminal's cursor is (-1 = unknown) */
static int  term_attr = -1;

static void out(const char *s) { while (*s) hal_uart_putc(*s++); }
static void out_num(u32 v) { char b[12]; utoa10(v, b); out(b); }
static void goto_xy(int x, int y) { out("\x1b["); out_num((u32)(y + 1)); hal_uart_putc(';'); out_num((u32)(x + 1)); hal_uart_putc('H'); term_x = x; term_y = y; }

static void set_attr(u8 a) {
    if (term_attr == a) return;
    switch (a) {
    case ATTR_DIM:    out("\x1b[0;90m");    break;
    case ATTR_HELP:   out("\x1b[0;30;46m"); break;
    case ATTR_STATUS: out("\x1b[0;7m");     break;
    default:          out("\x1b[0m");       break;
    }
    term_attr = a;
}

void term_init(void) {
    for (int y = 0; y < SCREEN_H; y++)
        for (int x = 0; x < SCREEN_W; x++) { cell_ch[y][x] = ' '; cell_at[y][x] = ATTR_NORMAL; sent_ch[y][x] = ' '; sent_at[y][x] = ATTR_NORMAL; }
    out("\x1b[0m\x1b[2J\x1b[H");
    term_attr = ATTR_NORMAL; term_x = 0; term_y = 0; want_x = want_y = 0;
}

void term_put_at(char c, u8 attr, int x, int y) {
    if (x < 0 || x >= SCREEN_W || y < 0 || y >= SCREEN_H) return;
    if (c < 0x20 || c > 0x7e) c = '?';             /* never send control characters to the terminal */
    cell_ch[y][x] = c; cell_at[y][x] = attr;
}

void term_set_cursor(int x, int y) { want_x = x; want_y = y; }

void term_flush(void) {
    for (int y = 0; y < SCREEN_H; y++) {
        for (int x = 0; x < SCREEN_W; x++) {
            if (cell_ch[y][x] == sent_ch[y][x] && cell_at[y][x] == sent_at[y][x]) continue;
            if (term_x != x || term_y != y) goto_xy(x, y);
            set_attr(cell_at[y][x]);
            hal_uart_putc(cell_ch[y][x]);
            sent_ch[y][x] = cell_ch[y][x]; sent_at[y][x] = cell_at[y][x];
            term_x++;
            if (term_x >= SCREEN_W) term_x = -1;     /* after the last column the cursor position is uncertain */
        }
    }
    set_attr(ATTR_NORMAL);
    goto_xy(want_x, want_y);
}

void term_shutdown(void) {
    out("\x1b[0m");
    goto_xy(0, SCREEN_H - 1);
    out("\r\n");
}
