#ifndef PIT_H
#define PIT_H

#include "../kernel/kernel.h"

void pit_init(void);
u32  pit_get_ticks(void);
void pit_sleep_ms(u32 ms);

#endif
