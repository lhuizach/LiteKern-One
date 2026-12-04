#ifndef KE_TERM_H
#define KE_TERM_H
#include "types.h"
/* Text screen on a serial terminal. The editor draws into a copy of the screen (like writing into VGA memory);
   term_flush() then sends only the cells that changed, as VT100 / ANSI escape codes. */
#define SCREEN_W 80
#define SCREEN_H 25

#define ATTR_NORMAL 0   /* plain text */
#define ATTR_DIM    1   /* line numbers, '~' */
#define ATTR_HELP   2   /* help row: black on cyan */
#define ATTR_STATUS 3   /* status bar: reverse video */

void term_init(void);                              /* clear the terminal */
void term_put_at(char c, u8 attr, int x, int y);   /* draw one cell (not sent until term_flush) */
void term_set_cursor(int x, int y);
void term_flush(void);
void term_shutdown(void);                          /* reset colours, put the cursor below the editor */
#endif
