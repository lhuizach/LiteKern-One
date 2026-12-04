#include "buffer.h"
#include "../drivers/vga.h"
#include "../lib/string.h"

#define EDITOR_ROWS    23
#define STATUS_ROW     24
#define LINE_NUM_WIDTH 5

static u32 scroll_offset;

void editor_ui_init(void) {
    scroll_offset = 0;
}

static void draw_status(const char *filename, GapBuffer *b) {
    u32 line = buf_cursor_line(b) + 1;
    u32 col  = buf_cursor_col(b) + 1;
    u32 total = buf_line_count(b);

    // Clear status row
    for (int x = 0; x < VGA_WIDTH; x++)
        vga_put_at(' ', 0x70, x, STATUS_ROW);

    // Filename and modified flag
    int x = 1;
    const char *fn = filename;
    while (*fn && x < 30) {
        vga_put_at(*fn, 0x70, x, STATUS_ROW);
        fn++; x++;
    }
    if (b->modified) {
        vga_put_at(' ', 0x70, x, STATUS_ROW); x++;
        vga_put_at('[', 0x70, x, STATUS_ROW); x++;
        vga_put_at('+', 0x70, x, STATUS_ROW); x++;
        vga_put_at(']', 0x70, x, STATUS_ROW); x++;
    }

    // Position info on the right
    char pos_buf[32];
    char num[12];
    strcpy(pos_buf, "Ln ");
    utoa(line, num, 10);
    strcat(pos_buf, num);
    strcat(pos_buf, " Col ");
    utoa(col, num, 10);
    strcat(pos_buf, num);
    strcat(pos_buf, "  ");
    utoa(total, num, 10);
    strcat(pos_buf, num);
    strcat(pos_buf, "L");

    int len = (int)strlen(pos_buf);
    int sx = VGA_WIDTH - len - 1;
    for (int i = 0; i < len; i++)
        vga_put_at(pos_buf[i], 0x70, sx + i, STATUS_ROW);
}

static void draw_line_number(int screen_row, u32 line_num) {
    char num[12];
    utoa(line_num + 1, num, 10);
    int len = (int)strlen(num);
    int start = LINE_NUM_WIDTH - 1 - len;

    for (int x = 0; x < LINE_NUM_WIDTH; x++) {
        char c = ' ';
        if (x >= start && x < start + len)
            c = num[x - start];
        vga_put_at(c, 0x08, x, screen_row);
    }
    vga_put_at(' ', 0x07, LINE_NUM_WIDTH - 1, screen_row);
}

void editor_ui_render(GapBuffer *b, const char *filename) {
    u32 cursor_line = buf_cursor_line(b);

    // Adjust scroll to keep cursor visible
    if (cursor_line < scroll_offset)
        scroll_offset = cursor_line;
    if (cursor_line >= scroll_offset + EDITOR_ROWS)
        scroll_offset = cursor_line - EDITOR_ROWS + 1;

    // Draw each visible line
    for (int row = 0; row < EDITOR_ROWS; row++) {
        u32 line = scroll_offset + (u32)row;

        if (line < buf_line_count(b)) {
            draw_line_number(row, line);

            u32 start = buf_line_start(b, line);
            u32 len   = buf_line_length(b, line);
            int text_width = VGA_WIDTH - LINE_NUM_WIDTH;

            for (int col = 0; col < text_width; col++) {
                char c = ' ';
                if ((u32)col < len)
                    c = buf_char_at(b, start + (u32)col);
                vga_put_at(c, 0x07, LINE_NUM_WIDTH + col, row);
            }
        } else {
            // Empty line — tilde like vi
            for (int x = 0; x < LINE_NUM_WIDTH; x++)
                vga_put_at(' ', 0x08, x, row);
            vga_put_at('~', 0x08, LINE_NUM_WIDTH, row);
            for (int x = LINE_NUM_WIDTH + 1; x < VGA_WIDTH; x++)
                vga_put_at(' ', 0x07, x, row);
        }
    }

    // Draw help row (row 23) — quick reference
    for (int x = 0; x < VGA_WIDTH; x++)
        vga_put_at(' ', 0x30, x, EDITOR_ROWS);
    const char *help = " ^S Save  ^O Open  ^Q Quit";
    for (int i = 0; help[i] && i < VGA_WIDTH; i++)
        vga_put_at(help[i], 0x30, i, EDITOR_ROWS);

    draw_status(filename, b);

    // Place hardware cursor
    u32 screen_line = cursor_line - scroll_offset;
    u32 screen_col  = buf_cursor_col(b) + LINE_NUM_WIDTH;
    vga_set_cursor((int)screen_col, (int)screen_line);
}
