/* @orig func_00109B48 0x00109B48 */
#include "ps2types.h"

extern void _print(char *str);

/*
 * func_00109B48 (putnum)
 * Formats a 32-bit integer as an 8-digit hexadecimal string on the stack
 * and passes it to func_00109730.
 */
void putnum(u32 val) {
    char buf[16];
    char *p;
    s32 i;

    p = buf;
    i = 7;
    do {
        u32 digit = (val >> (i << 2)) & 0xf;
        if (digit < 10) {
            digit += '0';
        } else {
            digit += 0x57;
        }
        *p++ = (char)digit;
    } while (--i >= 0);

    *p = '\0';
    _print(buf);
}
