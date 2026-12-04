#include "buffer.h"
#include "../drivers/vga.h"
#include "../drivers/keyboard.h"
#include "../fs/fat32.h"
#include "../lib/string.h"

extern void editor_ui_init(void);
extern void editor_ui_render(GapBuffer *b, const char *filename);
extern void kprintf(const char *fmt, ...);

static GapBuffer editor_buf;
static char current_filename[64];
static char file_data[BUFFER_MAX];

static void editor_save(void) {
    if (current_filename[0] == 0) return;

    FAT32Info *fi = fat32_get_info();
    u32 len = buf_to_flat(&editor_buf, file_data, BUFFER_MAX);

    if (fat32_write_file(fi->root_cluster, current_filename, file_data, len)) {
        editor_buf.modified = false;
    }
}

static void editor_open(const char *name) {
    FAT32Info *fi = fat32_get_info();
    FAT32DirEntry entry;

    strncpy(current_filename, name, sizeof(current_filename) - 1);
    current_filename[sizeof(current_filename) - 1] = 0;

    if (fat32_find_entry(fi->root_cluster, name, &entry)) {
        i32 bytes = fat32_read_file(&entry, file_data, BUFFER_MAX);
        if (bytes > 0) {
            buf_from_flat(&editor_buf, file_data, (u32)bytes);
        } else {
            buf_init(&editor_buf);
        }
    } else {
        buf_init(&editor_buf);
    }
}

static void editor_prompt_open(void) {
    // Simple inline filename prompt on the status bar
    vga_set_color(VGA_WHITE, VGA_BLUE);
    for (int x = 0; x < VGA_WIDTH; x++)
        vga_put_at(' ', 0x1F, x, 24);

    const char *prompt = "Open file: ";
    for (int i = 0; prompt[i]; i++)
        vga_put_at(prompt[i], 0x1F, i, 24);

    char name[64];
    int pos = 0;
    vga_set_cursor((int)strlen(prompt), 24);

    for (;;) {
        u16 key = keyboard_getchar();
        if (key == KEY_ESCAPE) return;
        if (key == KEY_ENTER || key == '\n') {
            name[pos] = 0;
            if (pos > 0) editor_open(name);
            return;
        }
        if (key == '\b' || key == KEY_BACKSPACE) {
            if (pos > 0) {
                pos--;
                vga_put_at(' ', 0x1F, (int)strlen(prompt) + pos, 24);
                vga_set_cursor((int)strlen(prompt) + pos, 24);
            }
            continue;
        }
        if (key >= 0x20 && key <= 0xFF && pos < 62) {
            name[pos] = (char)key;
            vga_put_at((char)key, 0x1F, (int)strlen(prompt) + pos, 24);
            pos++;
            vga_set_cursor((int)strlen(prompt) + pos, 24);
        }
    }
}

void editor_run(const char *filename) {
    buf_init(&editor_buf);
    editor_ui_init();

    if (filename && filename[0]) {
        editor_open(filename);
    } else {
        current_filename[0] = 0;
    }

    vga_clear();
    editor_ui_render(&editor_buf, current_filename);

    for (;;) {
        u16 key = keyboard_getchar();

        switch (key) {
        case KEY_CTRL_Q:
            return;

        case KEY_CTRL_S:
            editor_save();
            break;

        case KEY_CTRL_O:
            editor_prompt_open();
            break;

        case KEY_UP:
            buf_move_up(&editor_buf);
            break;

        case KEY_DOWN:
            buf_move_down(&editor_buf);
            break;

        case KEY_LEFT:
            buf_move_left(&editor_buf);
            break;

        case KEY_RIGHT:
            buf_move_right(&editor_buf);
            break;

        case KEY_HOME:
            buf_move_home(&editor_buf);
            break;

        case KEY_END:
            buf_move_end(&editor_buf);
            break;

        case KEY_PGUP: {
            for (int i = 0; i < 20; i++) buf_move_up(&editor_buf);
            break;
        }

        case KEY_PGDN: {
            for (int i = 0; i < 20; i++) buf_move_down(&editor_buf);
            break;
        }

        case KEY_DELETE:
            buf_delete_forward(&editor_buf);
            break;

        case KEY_BACKSPACE:
            buf_delete(&editor_buf);
            break;

        case KEY_ENTER:
            buf_insert(&editor_buf, '\n');
            break;

        case KEY_TAB:
            for (int i = 0; i < 4; i++)
                buf_insert(&editor_buf, ' ');
            break;

        default:
            if (key >= 0x20 && key <= 0xFF)
                buf_insert(&editor_buf, (char)key);
            break;
        }

        editor_ui_render(&editor_buf, current_filename);
    }
}
