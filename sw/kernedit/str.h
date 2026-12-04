#ifndef KE_STR_H
#define KE_STR_H
#include "types.h"
/* Tiny replacements for the C library (there is none). No multiply/divide, so it runs on plain RV32I. */
size_t strlen(const char *s);
int    strcmp(const char *a, const char *b);
void  *memcpy(void *dst, const void *src, size_t n);
void  *memset(void *dst, int c, size_t n);
void  *memmove(void *dst, const void *src, size_t n);
int    memcmp(const void *a, const void *b, size_t n);
/* write v in decimal into out (zero-terminated), return length. Uses subtraction, not division. */
int    utoa10(u32 v, char *out);
#endif
