#ifndef KE_KEYS_H
#define KE_KEYS_H
#include "types.h"
#define KEY_NONE      0
#define KEY_BACKSPACE 0x08
#define KEY_TAB       0x09
#define KEY_ENTER     0x0A
#define KEY_ESCAPE    0x1B
#define KEY_UP        0x100
#define KEY_DOWN      0x101
#define KEY_LEFT      0x102
#define KEY_RIGHT     0x103
#define KEY_HOME      0x104
#define KEY_END       0x105
#define KEY_PGUP      0x106
#define KEY_PGDN      0x107
#define KEY_DELETE    0x108
#define KEY_INSERT    0x109
#define KEY_CTRL_O    0x0F
#define KEY_CTRL_Q    0x11
#define KEY_CTRL_S    0x13

/* Wait for a key and decode serial input (letters, control keys, ESC [ ... sequences) into one key code.
   Returns KEY_NONE for a sequence it does not understand (ignore it). */
u16 key_get(void);
#endif
