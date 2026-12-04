#include "keys.h"
#include "hal.h"

/* A lone ESC key press and the start of an arrow-key sequence look the same, so after ESC we wait a short
   moment (counted in loops, since there is no timer) for the next byte. */
#define ESC_WAIT_LOOPS 200000

static int next_byte(void) {          /* -1 if nothing arrives in time */
    for (int i = 0; i < ESC_WAIT_LOOPS; i++)
        if (hal_uart_has_key()) return hal_uart_getc();
    return -1;
}

static u16 decode_escape(void) {
    int c = next_byte();
    if (c < 0) return KEY_ESCAPE;                       /* really just the Esc key */
    if (c != '[' && c != 'O') return KEY_NONE;          /* Alt+key etc: ignore */
    int param = 0, final = 0;
    for (;;) {
        c = next_byte();
        if (c < 0) return KEY_NONE;
        if (c >= '0' && c <= '9') { param = param * 10 + (c - '0'); continue; }   /* small constant multiply: compiles to shifts+adds */
        if (c == ';') { param = 0; continue; }          /* modifiers: ignore, keep the key */
        final = c;
        break;
    }
    switch (final) {
    case 'A': return KEY_UP;
    case 'B': return KEY_DOWN;
    case 'C': return KEY_RIGHT;
    case 'D': return KEY_LEFT;
    case 'H': return KEY_HOME;
    case 'F': return KEY_END;
    case '~':
        switch (param) {
        case 1: case 7: return KEY_HOME;
        case 2: return KEY_INSERT;
        case 3: return KEY_DELETE;
        case 4: case 8: return KEY_END;
        case 5: return KEY_PGUP;
        case 6: return KEY_PGDN;
        }
        return KEY_NONE;
    }
    return KEY_NONE;
}

u16 key_get(void) {
    static bool last_was_cr;                            /* so that CR LF (pasted Windows text) counts as one Enter */
    u8 c = hal_uart_getc();
    bool was_cr = last_was_cr;
    last_was_cr = (c == '\r');
    if (c == 0x1b) return decode_escape();
    if (c == 0x7f) return KEY_BACKSPACE;
    if (c == '\r') return KEY_ENTER;
    if (c == '\n') return was_cr ? KEY_NONE : KEY_ENTER;
    return c;
}
