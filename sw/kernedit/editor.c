#include "buffer.h"
#include "keys.h"
#include "fs_ram.h"
#include "str.h"
#include "ui.h"

static GapBuffer editor_buf;
static char current_filename[FS_NAME_MAX + 1];
static char file_data[BUFFER_MAX];
static char message[48];

static void set_message(const char *a, const char *b) {
    int n = 0;
    while (*a && n < (int)sizeof message - 1) message[n++] = *a++;
    while (b && *b && n < (int)sizeof message - 1) message[n++] = *b++;
    message[n] = 0;
}

static void editor_save(void) {
    if (current_filename[0] == 0) {
        char name[FS_NAME_MAX + 1];
        if (!editor_ui_prompt("Save as:", name, sizeof name) || name[0] == 0) { set_message("Save cancelled", 0); return; }
        size_t n = strlen(name);
        memcpy(current_filename, name, n + 1);
    }
    u32 len = buf_to_flat(&editor_buf, file_data, BUFFER_MAX);
    if (fs_save(current_filename, file_data, len)) {
        editor_buf.modified = false;
        char num[12]; utoa10(len, num);
        char text[40]; int n = 0;
        const char *p = "Saved "; while (*p) text[n++] = *p++;
        p = num; while (*p) text[n++] = *p++;
        p = " bytes"; while (*p) text[n++] = *p++;
        text[n] = 0;
        set_message(text, 0);
    } else {
        set_message("Save FAILED (store full or bad name)", 0);
    }
}

static void editor_open(const char *name) {
    size_t n = strlen(name);
    if (n > FS_NAME_MAX) { set_message("Name too long", 0); return; }
    memcpy(current_filename, name, n + 1);
    int bytes = fs_load(name, file_data, BUFFER_MAX);
    if (bytes >= 0) {
        buf_from_flat(&editor_buf, file_data, (u32)bytes);
        set_message("Opened ", name);
    } else {
        buf_init(&editor_buf);
        set_message("New file: ", name);
    }
}

void editor_run(const char *filename) {
    buf_init(&editor_buf);
    editor_ui_init();
    current_filename[0] = 0;
    message[0] = 0;
    if (filename && filename[0]) editor_open(filename);
    else set_message("Welcome to KernEdit. Try: ^O readme.txt", 0);

    u16 confirm = 0;       /* key that must be pressed again to confirm throwing away unsaved text */
    for (;;) {
        editor_ui_render(&editor_buf, current_filename, message);
        u16 key = key_get();
        if (key == KEY_NONE) continue;
        message[0] = 0;

        if (confirm && key != confirm) confirm = 0;

        switch (key) {
        case KEY_CTRL_Q:
            if (editor_buf.modified && confirm != KEY_CTRL_Q) { confirm = KEY_CTRL_Q; set_message("Unsaved changes! ^Q again to quit", 0); break; }
            return;
        case KEY_CTRL_S:
            editor_save();
            break;
        case KEY_CTRL_O: {
            if (editor_buf.modified && confirm != KEY_CTRL_O) { confirm = KEY_CTRL_O; set_message("Unsaved changes! ^O again to open", 0); break; }
            confirm = 0;
            char name[FS_NAME_MAX + 1];
            if (editor_ui_prompt("Open file:", name, sizeof name) && name[0]) editor_open(name);
            break; }
        case KEY_UP:     buf_move_up(&editor_buf); break;
        case KEY_DOWN:   buf_move_down(&editor_buf); break;
        case KEY_LEFT:   buf_move_left(&editor_buf); break;
        case KEY_RIGHT:  buf_move_right(&editor_buf); break;
        case KEY_HOME:   buf_move_home(&editor_buf); break;
        case KEY_END:    buf_move_end(&editor_buf); break;
        case KEY_PGUP:   for (int i = 0; i < 20; i++) buf_move_up(&editor_buf); break;
        case KEY_PGDN:   for (int i = 0; i < 20; i++) buf_move_down(&editor_buf); break;
        case KEY_DELETE: buf_delete_forward(&editor_buf); break;
        case KEY_BACKSPACE: buf_delete(&editor_buf); break;
        case KEY_ENTER:  buf_insert(&editor_buf, '\n'); break;
        case KEY_TAB:    for (int i = 0; i < 4; i++) buf_insert(&editor_buf, ' '); break;
        default:
            if (key >= 0x20 && key < 0x7f) buf_insert(&editor_buf, (char)key);
            break;
        }
    }
}
