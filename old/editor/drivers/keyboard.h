#ifndef KEYBOARD_H
#define KEYBOARD_H

#include "../kernel/kernel.h"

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
#define KEY_DELETE     0x108
#define KEY_INSERT     0x109

#define KEY_CTRL_A    0x01
#define KEY_CTRL_C    0x03
#define KEY_CTRL_O    0x0F
#define KEY_CTRL_Q    0x11
#define KEY_CTRL_S    0x13
#define KEY_CTRL_X    0x18

void keyboard_init(void);
u16  keyboard_getchar(void);
bool keyboard_has_key(void);

#endif
