#ifndef KE_BUFFER_H
#define KE_BUFFER_H
#include "types.h"

#define BUFFER_MAX 32768      /* the old editor used 65536; smaller here so the RAM file store stays small */

/* Gap buffer: the text sits in one array with an empty "gap" that follows the cursor,
   so typing at the cursor is fast. Ported from the old editor (old/editor/editor/buffer.c). */
typedef struct {
    char data[BUFFER_MAX];
    u32  gap_start;
    u32  gap_end;
    u32  cursor;
    bool modified;
} GapBuffer;

void buf_init(GapBuffer *b);
void buf_insert(GapBuffer *b, char c);
void buf_delete(GapBuffer *b);
void buf_delete_forward(GapBuffer *b);
void buf_move_left(GapBuffer *b);
void buf_move_right(GapBuffer *b);
void buf_move_to(GapBuffer *b, u32 pos);
u32  buf_length(GapBuffer *b);
char buf_char_at(GapBuffer *b, u32 pos);
u32  buf_line_count(GapBuffer *b);
u32  buf_cursor_line(GapBuffer *b);
u32  buf_cursor_col(GapBuffer *b);
u32  buf_line_start(GapBuffer *b, u32 line);
u32  buf_line_length(GapBuffer *b, u32 line);
void buf_move_up(GapBuffer *b);
void buf_move_down(GapBuffer *b);
void buf_move_home(GapBuffer *b);
void buf_move_end(GapBuffer *b);
u32  buf_to_flat(GapBuffer *b, char *out, u32 max);
void buf_from_flat(GapBuffer *b, const char *data, u32 len);

#endif
