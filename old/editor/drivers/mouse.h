#ifndef MOUSE_H
#define MOUSE_H

#include "../kernel/kernel.h"

typedef struct {
    i32 x;
    i32 y;
    bool left;
    bool right;
    bool middle;
} MouseState;

void mouse_init(void);
MouseState mouse_get_state(void);
bool mouse_has_event(void);
MouseState mouse_poll_event(void);

#endif
