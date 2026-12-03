/* @orig func_0011CB90 0x0011CB90 */
#include "ps2types.h"

// Formats an exponent prefix and value into a character buffer.
// Param a0 (out): destination string buffer
// Param a1 (exp): exponent value (signed integer)
// Param a2 (ch):  exponent character (e.g. 'e' or 'E')
// Returns the total number of characters written.
s32 exponent(u8 *out, s32 exp, u8 ch) {
    u8 *p = out + 2;
    u8 buf[308];
    u8 *end = &buf[308];
    u8 *ptr = end;

    *out = ch;
    if (exp < 0) {
        exp = -exp;
        out[1] = '-';
    } else {
        out[1] = '+';
    }

    if (exp < 10) {
        *p++ = '0';
        *p++ = (u8)exp + '0';
    } else {
        do {
            *--ptr = (u8)(exp % 10) + '0';
            exp /= 10;
        } while (exp >= 10);
        *--ptr = (u8)exp + '0';

        while (ptr < end) {
            *p++ = *ptr++;
        }
    }

    return (s32)(p - out);
}
