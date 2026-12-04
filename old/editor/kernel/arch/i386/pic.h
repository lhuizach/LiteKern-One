#ifndef PIC_H
#define PIC_H

#include "../../kernel.h"

void pic_init(void);
void pic_send_eoi(u8 irq);
void pic_set_mask(u8 irq);
void pic_clear_mask(u8 irq);

#endif
