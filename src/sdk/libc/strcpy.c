/* @orig func_0011AF44 0x0011AF44 */
#include "ps2types.h"

/*
 * func_0011AF44 (strcpy)
 * Copies null-terminated string src to dest, returning dest.
 */
char *strcpy(char *dest, const char *src) {
    char *d = dest;
    const char *s = src;
    while ((*d++ = *s++) != '\0') {
    }
    return dest;
}
