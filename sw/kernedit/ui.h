#ifndef KE_UI_H
#define KE_UI_H
#include "buffer.h"
void editor_ui_init(void);
void editor_ui_render(GapBuffer *b, const char *filename, const char *msg);
bool editor_ui_prompt(const char *label, char *out, int max);
#endif
