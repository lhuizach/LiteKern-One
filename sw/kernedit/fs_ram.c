#include "fs_ram.h"
#include "buffer.h"       /* for BUFFER_MAX: a file never needs to be bigger than the editor can hold */
#include "str.h"

static struct {
    bool used;
    char name[FS_NAME_MAX + 1];
    u32  len;
    char data[BUFFER_MAX];
} files[FS_FILES];

static int find(const char *name) {
    for (int i = 0; i < FS_FILES; i++)
        if (files[i].used && strcmp(files[i].name, name) == 0) return i;
    return -1;
}

bool fs_save(const char *name, const char *data, u32 len) {
    size_t n = strlen(name);
    if (n == 0 || n > FS_NAME_MAX || len > BUFFER_MAX) return false;
    int i = find(name);
    if (i < 0) {
        for (int k = 0; k < FS_FILES; k++) if (!files[k].used) { i = k; break; }
        if (i < 0) return false;
        files[i].used = true;
        memcpy(files[i].name, name, n + 1);
    }
    memcpy(files[i].data, data, len);
    files[i].len = len;
    return true;
}

int fs_load(const char *name, char *out, u32 max) {
    int i = find(name);
    if (i < 0) return -1;
    u32 n = files[i].len < max ? files[i].len : max;
    memcpy(out, files[i].data, n);
    return (int)n;
}

void fs_init(void) {
    static const char readme[] =
        "Welcome to KernEdit!\n"
        "\n"
        "This is the LiteKern text editor, running on a RISC-V machine\n"
        "with no operating system underneath.\n"
        "\n"
        "  Ctrl+S  save (asks for a name if the text has none)\n"
        "  Ctrl+O  open a file by name\n"
        "  Ctrl+Q  quit\n"
        "\n"
        "Files live in memory only and are gone after a reset.\n";
    fs_save("readme.txt", readme, (u32)(sizeof readme - 1));
}
