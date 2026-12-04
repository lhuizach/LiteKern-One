#include "buffer.h"
#include "term.h"
#include "str.h"
#include "ui.h"
#include "keys.h"

#define EDITOR_ROWS    23
#define HELP_ROW       23
#define STATUS_ROW     24
#define LINE_NUM_WIDTH 5
#define TEXT_WIDTH     (SCREEN_W - LINE_NUM_WIDTH)

static u32 scroll_offset;    /* first visible line */
static u32 hscroll;          /* first visible column (for long lines) */

void editor_ui_init(void) { scroll_offset = 0; hscroll = 0; }

static void put_str(const char *s, u8 attr, int x, int y, int max_x) {
    for (; *s && x < max_x; s++, x++) term_put_at(*s, attr, x, y);
}

static void fill_row(int y, int from, int to, char c, u8 attr) {
    for (int x = from; x < to; x++) term_put_at(c, attr, x, y);
}

static void draw_status(const char *filename, GapBuffer *b, u32 line, u32 col, u32 total) {
    fill_row(STATUS_ROW, 0, SCREEN_W, ' ', ATTR_STATUS);
    int x = 1;
    const char *name = filename[0] ? filename : "[no name]";
    for (; *name && x < 30; name++, x++) term_put_at(*name, ATTR_STATUS, x, STATUS_ROW);
    if (b->modified) { put_str(" [+]", ATTR_STATUS, x, STATUS_ROW, SCREEN_W); }

    char pos[40]; char num[12]; int n = 0;
    const char *p;
    p = "Ln ";  while (*p) pos[n++] = *p++;
    utoa10(line, num);  p = num; while (*p) pos[n++] = *p++;
    p = " Col "; while (*p) pos[n++] = *p++;
    utoa10(col, num);   p = num; while (*p) pos[n++] = *p++;
    p = "  ";   while (*p) pos[n++] = *p++;
    utoa10(total, num); p = num; while (*p) pos[n++] = *p++;
    pos[n++] = 'L'; pos[n] = 0;
    put_str(pos, ATTR_STATUS, SCREEN_W - n - 1, STATUS_ROW, SCREEN_W);
}

void editor_ui_render(GapBuffer *b, const char *filename, const char *msg) {
    u32 cursor_line = buf_cursor_line(b);
    u32 cursor_col  = buf_cursor_col(b);
    u32 total_lines = buf_line_count(b);

    /* keep the cursor on screen */
    if (cursor_line < scroll_offset) scroll_offset = cursor_line;
    if (cursor_line >= scroll_offset + EDITOR_ROWS) scroll_offset = cursor_line - EDITOR_ROWS + 1;
    if (cursor_col < hscroll) hscroll = cursor_col;
    if (cursor_col >= hscroll + TEXT_WIDTH) hscroll = cursor_col - TEXT_WIDTH + 1;

    /* blank all editor rows with "~" for rows past the end of the text */
    for (int row = 0; row < EDITOR_ROWS; row++) {
        u32 line = scroll_offset + (u32)row;
        fill_row(row, 0, SCREEN_W, ' ', ATTR_NORMAL);
        if (line < total_lines) {
            char num[12]; int len = utoa10(line + 1, num);
            int start = LINE_NUM_WIDTH - 1 - len;
            for (int i = 0; i < len; i++) term_put_at(num[i], ATTR_DIM, start + i, row);
        } else {
            term_put_at('~', ATTR_DIM, LINE_NUM_WIDTH, row);
        }
    }

    /* draw the text in one pass over the buffer (the old code walked the buffer once per row) */
    u32 len = buf_length(b), line = 0, col = 0;
    for (u32 i = 0; i < len && line < scroll_offset + EDITOR_ROWS; i++) {
        char c = buf_char_at(b, i);
        if (c == '\n') { line++; col = 0; continue; }
        if (line >= scroll_offset && col >= hscroll && col < hscroll + TEXT_WIDTH)
            term_put_at(c, ATTR_NORMAL, LINE_NUM_WIDTH + (int)(col - hscroll), (int)(line - scroll_offset));
        col++;
    }

    /* help row and message */
    fill_row(HELP_ROW, 0, SCREEN_W, ' ', ATTR_HELP);
    put_str(" ^S Save  ^O Open  ^Q Quit", ATTR_HELP, 0, HELP_ROW, SCREEN_W);
    if (msg && msg[0]) put_str(msg, ATTR_HELP, 28, HELP_ROW, SCREEN_W);

    draw_status(filename, b, cursor_line + 1, cursor_col + 1, total_lines);

    term_set_cursor(LINE_NUM_WIDTH + (int)(cursor_col - hscroll), (int)(cursor_line - scroll_offset));
    term_flush();
}

/* One-line prompt on the status row. Returns true on Enter (text in out), false if Esc was pressed. */
bool editor_ui_prompt(const char *label, char *out, int max) {
    int pos = 0, lx = (int)strlen(label) + 1;
    out[0] = 0;
    for (;;) {
        fill_row(STATUS_ROW, 0, SCREEN_W, ' ', ATTR_STATUS);
        put_str(label, ATTR_STATUS, 1, STATUS_ROW, SCREEN_W);
        put_str(out, ATTR_STATUS, lx + 1, STATUS_ROW, SCREEN_W);
        term_set_cursor(lx + 1 + pos, STATUS_ROW);
        term_flush();
        u16 k = key_get();
        if (k == KEY_ESCAPE) return false;
        if (k == KEY_ENTER)  return true;
        if (k == KEY_BACKSPACE) { if (pos > 0) out[--pos] = 0; continue; }
        if (k >= 0x20 && k < 0x7f && pos < max - 1 && lx + 1 + pos < SCREEN_W - 1) { out[pos++] = (char)k; out[pos] = 0; }
    }
}
