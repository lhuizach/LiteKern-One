/* Native (PC) test of the gap buffer: random operations compared with a simple reference model (a plain string). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../sw/kernedit/buffer.h"

static GapBuffer b;
static char ref[BUFFER_MAX + 1];  /* reference text */
static u32 ref_len, ref_cur;
static long checks = 0, errors = 0;

#define CHECK(cond, ...) do { checks++; if (!(cond)) { errors++; if (errors <= 10) { printf("FAIL: " __VA_ARGS__); printf("\n"); } } } while (0)

/* reference helpers, written separately and in the simplest possible way */
static u32 r_lines(void) { u32 n = 1; for (u32 i = 0; i < ref_len; i++) if (ref[i] == '\n') n++; return n; }
static u32 r_line_of(u32 pos) { u32 n = 0; for (u32 i = 0; i < pos; i++) if (ref[i] == '\n') n++; return n; }
static u32 r_col_of(u32 pos) { u32 c = 0; while (pos > 0 && ref[pos - 1] != '\n') { pos--; c++; } return c; }
static u32 r_line_start(u32 line) { u32 l = 0; for (u32 i = 0; i < ref_len; i++) { if (l == line) return i; if (ref[i] == '\n') l++; } return ref_len; }
static u32 r_line_len(u32 line) { u32 s = r_line_start(line), e = s; while (e < ref_len && ref[e] != '\n') e++; return e - s; }

static void compare(const char *what) {
    CHECK(buf_length(&b) == ref_len, "%s: length %u vs %u", what, buf_length(&b), ref_len);
    CHECK(b.cursor == ref_cur, "%s: cursor %u vs %u", what, b.cursor, ref_cur);
    char flat[BUFFER_MAX + 1];
    u32 n = buf_to_flat(&b, flat, BUFFER_MAX);
    CHECK(n == ref_len && memcmp(flat, ref, ref_len) == 0, "%s: text differs", what);
    CHECK(buf_line_count(&b) == r_lines(), "%s: line count", what);
    CHECK(buf_cursor_line(&b) == r_line_of(ref_cur), "%s: cursor line", what);
    CHECK(buf_cursor_col(&b) == r_col_of(ref_cur), "%s: cursor col", what);
}

int main(void) {
    srand(12345);
    buf_init(&b); ref_len = ref_cur = 0;
    compare("start");
    CHECK(buf_char_at(&b, 0) == 0, "char_at on empty buffer");

    const char alphabet[] = "abc \n\nxyz";   /* many newlines to exercise line logic */
    for (long step = 0; step < 300000; step++) {
        int op = rand() % 14;
        const char *name = "";
        switch (op) {
        case 0: case 1: case 2: case 3: {                          /* insert */
            char c = alphabet[rand() % (sizeof alphabet - 1)];
            name = "insert";
            buf_insert(&b, c);
            if (ref_len < BUFFER_MAX) { memmove(ref + ref_cur + 1, ref + ref_cur, ref_len - ref_cur); ref[ref_cur++] = c; ref_len++; }
            break; }
        case 4: case 5:                                            /* backspace */
            name = "backspace"; buf_delete(&b);
            if (ref_cur > 0) { memmove(ref + ref_cur - 1, ref + ref_cur, ref_len - ref_cur); ref_cur--; ref_len--; }
            break;
        case 6:                                                    /* delete forward */
            name = "delete"; buf_delete_forward(&b);
            if (ref_cur < ref_len) { memmove(ref + ref_cur, ref + ref_cur + 1, ref_len - ref_cur - 1); ref_len--; }
            break;
        case 7: name = "left";  buf_move_left(&b);  if (ref_cur > 0) ref_cur--; break;
        case 8: name = "right"; buf_move_right(&b); if (ref_cur < ref_len) ref_cur++; break;
        case 9: { name = "up"; buf_move_up(&b);
            u32 line = r_line_of(ref_cur);
            if (line > 0) { u32 col = r_col_of(ref_cur), pl = r_line_len(line - 1); ref_cur = r_line_start(line - 1) + (col < pl ? col : pl); }
            break; }
        case 10: { name = "down"; buf_move_down(&b);
            u32 line = r_line_of(ref_cur);
            if (line + 1 < r_lines()) { u32 col = r_col_of(ref_cur), nl = r_line_len(line + 1); ref_cur = r_line_start(line + 1) + (col < nl ? col : nl); }
            break; }
        case 11: name = "home"; buf_move_home(&b); ref_cur = r_line_start(r_line_of(ref_cur)); break;
        case 12: name = "end";  buf_move_end(&b);  { u32 l = r_line_of(ref_cur); ref_cur = r_line_start(l) + r_line_len(l); } break;
        case 13: { name = "move_to"; u32 p = (u32)(rand() % (ref_len + 3)); buf_move_to(&b, p); ref_cur = p > ref_len ? ref_len : p; break; }
        }
        if (step % 7 == 0 || step < 2000) compare(name);   /* full compare often, cheap checks always below */
        else { CHECK(b.cursor == ref_cur, "%s: cursor", name); CHECK(buf_length(&b) == ref_len, "%s: length", name); }
        /* keep the text from growing without end so deletes are exercised too */
        if (ref_len > 3000 && rand() % 3 == 0) { for (int k = 0; k < 400; k++) { buf_delete_forward(&b); if (ref_cur < ref_len) { memmove(ref + ref_cur, ref + ref_cur + 1, ref_len - ref_cur - 1); ref_len--; } } }
    }
    compare("after random run");

    /* char_at and from_flat */
    for (u32 i = 0; i < ref_len; i += 13) CHECK(buf_char_at(&b, i) == ref[i], "char_at %u", i);
    CHECK(buf_char_at(&b, ref_len) == 0, "char_at past the end");
    const char *txt = "line one\nline two\n\nlast";
    buf_from_flat(&b, txt, (u32)strlen(txt));
    memcpy(ref, txt, strlen(txt)); ref_len = (u32)strlen(txt); ref_cur = 0;
    compare("from_flat");
    CHECK(!b.modified, "from_flat leaves modified = false");
    buf_insert(&b, 'X');
    CHECK(b.modified, "insert sets modified");

    /* fill the buffer completely: extra inserts must be ignored, not overflow */
    buf_init(&b);
    for (u32 i = 0; i < BUFFER_MAX + 100; i++) buf_insert(&b, (char)('a' + i % 26));
    CHECK(buf_length(&b) == BUFFER_MAX, "full buffer length %u", buf_length(&b));
    CHECK(b.cursor == BUFFER_MAX, "full buffer cursor");
    buf_move_to(&b, 5); buf_insert(&b, 'Z');
    CHECK(buf_length(&b) == BUFFER_MAX, "insert into full buffer is ignored");
    buf_delete(&b);
    buf_insert(&b, 'Z');
    CHECK(buf_char_at(&b, 4) == 'Z' && buf_length(&b) == BUFFER_MAX, "delete then insert in a full buffer");

    printf("checks run: %ld, errors: %ld\n", checks, errors);
    printf(errors == 0 ? "PASS\n" : "FAILED\n");
    return errors != 0;
}
