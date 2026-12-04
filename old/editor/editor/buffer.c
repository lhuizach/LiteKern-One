#include "buffer.h"
#include "../lib/string.h"

void buf_init(GapBuffer *b) {
    b->gap_start = 0;
    b->gap_end = BUFFER_MAX;
    b->cursor = 0;
    b->modified = false;
}

static void buf_move_gap(GapBuffer *b, u32 pos) {
    while (b->gap_start < pos) {
        b->data[b->gap_start] = b->data[b->gap_end];
        b->gap_start++;
        b->gap_end++;
    }
    while (b->gap_start > pos) {
        b->gap_start--;
        b->gap_end--;
        b->data[b->gap_end] = b->data[b->gap_start];
    }
}

void buf_insert(GapBuffer *b, char c) {
    if (b->gap_start == b->gap_end) return; // full
    buf_move_gap(b, b->cursor);
    b->data[b->gap_start] = c;
    b->gap_start++;
    b->cursor++;
    b->modified = true;
}

void buf_delete(GapBuffer *b) {
    if (b->cursor == 0) return;
    buf_move_gap(b, b->cursor);
    b->gap_start--;
    b->cursor--;
    b->modified = true;
}

void buf_delete_forward(GapBuffer *b) {
    if (b->cursor >= buf_length(b)) return;
    buf_move_gap(b, b->cursor);
    b->gap_end++;
    b->modified = true;
}

void buf_move_left(GapBuffer *b) {
    if (b->cursor > 0) b->cursor--;
}

void buf_move_right(GapBuffer *b) {
    if (b->cursor < buf_length(b)) b->cursor++;
}

void buf_move_to(GapBuffer *b, u32 pos) {
    u32 len = buf_length(b);
    b->cursor = (pos > len) ? len : pos;
}

u32 buf_length(GapBuffer *b) {
    return BUFFER_MAX - (b->gap_end - b->gap_start);
}

char buf_char_at(GapBuffer *b, u32 pos) {
    if (pos >= buf_length(b)) return 0;
    if (pos < b->gap_start)
        return b->data[pos];
    return b->data[b->gap_end + (pos - b->gap_start)];
}

u32 buf_line_count(GapBuffer *b) {
    u32 lines = 1;
    u32 len = buf_length(b);
    for (u32 i = 0; i < len; i++) {
        if (buf_char_at(b, i) == '\n') lines++;
    }
    return lines;
}

u32 buf_cursor_line(GapBuffer *b) {
    u32 line = 0;
    for (u32 i = 0; i < b->cursor; i++) {
        if (buf_char_at(b, i) == '\n') line++;
    }
    return line;
}

u32 buf_cursor_col(GapBuffer *b) {
    u32 col = 0;
    for (u32 i = b->cursor; i > 0; i--) {
        if (buf_char_at(b, i - 1) == '\n') break;
        col++;
    }
    return col;
}

u32 buf_line_start(GapBuffer *b, u32 line) {
    u32 cur_line = 0;
    u32 len = buf_length(b);
    for (u32 i = 0; i < len; i++) {
        if (cur_line == line) return i;
        if (buf_char_at(b, i) == '\n') cur_line++;
    }
    return len;
}

u32 buf_line_length(GapBuffer *b, u32 line) {
    u32 start = buf_line_start(b, line);
    u32 len = buf_length(b);
    u32 end = start;
    while (end < len && buf_char_at(b, end) != '\n')
        end++;
    return end - start;
}

void buf_move_up(GapBuffer *b) {
    u32 line = buf_cursor_line(b);
    if (line == 0) return;
    u32 col = buf_cursor_col(b);
    u32 prev_start = buf_line_start(b, line - 1);
    u32 prev_len = buf_line_length(b, line - 1);
    u32 new_col = (col < prev_len) ? col : prev_len;
    b->cursor = prev_start + new_col;
}

void buf_move_down(GapBuffer *b) {
    u32 line = buf_cursor_line(b);
    u32 total = buf_line_count(b);
    if (line + 1 >= total) return;
    u32 col = buf_cursor_col(b);
    u32 next_start = buf_line_start(b, line + 1);
    u32 next_len = buf_line_length(b, line + 1);
    u32 new_col = (col < next_len) ? col : next_len;
    b->cursor = next_start + new_col;
}

void buf_move_home(GapBuffer *b) {
    u32 line = buf_cursor_line(b);
    b->cursor = buf_line_start(b, line);
}

void buf_move_end(GapBuffer *b) {
    u32 line = buf_cursor_line(b);
    b->cursor = buf_line_start(b, line) + buf_line_length(b, line);
}

u32 buf_to_flat(GapBuffer *b, char *out, u32 max) {
    u32 len = buf_length(b);
    if (len > max) len = max;
    for (u32 i = 0; i < len; i++)
        out[i] = buf_char_at(b, i);
    return len;
}

void buf_from_flat(GapBuffer *b, const char *data, u32 len) {
    buf_init(b);
    if (len > BUFFER_MAX) len = BUFFER_MAX;
    for (u32 i = 0; i < len; i++)
        buf_insert(b, data[i]);
    b->cursor = 0;
    b->modified = false;
}
