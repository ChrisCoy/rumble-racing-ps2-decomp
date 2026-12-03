/* @orig func_0011A5D8 0x0011A5D8 */
#include "ps2types.h"

/*
 * _d2b: Converts a double-precision floating-point number (passed as 64-bit bits)
 * into a multi-precision integer (BigInt) representation, returning an allocated
 * BigInt structure and setting the binary exponent (*e) and precision/bit count (*bits).
 * Standard d2b routine from David M. Gay's dtoa.c / gdtoa library.
 */

struct BigInt {
    struct BigInt *next;
    s32 k;
    s32 maxwds;
    s32 sign;
    s32 wds;
    u32 x[1];
};

extern struct BigInt *_Balloc(s32 k, s32 maxwds);
extern s32 _hi0bits(u32 x);
extern s32 _lo0bits(u32 *x);

struct BigInt *_d2b(u32 unused, u64 d_bits, s32 *e, s32 *bits) {
    struct BigInt *b;
    u32 u[2];
    u32 y, z;
    u32 exp;
    s32 k;
    s32 shift;

    b = _Balloc(unused, 1);

    y = (u32)(d_bits >> 32);
    z = (u32)d_bits;

    exp = (y & 0x7FFFFFFF) >> 20;
    y &= 0x000FFFFF;

    if (exp != 0) {
        y |= 0x00100000;
    }

    u[1] = y;
    u[0] = z;

    if (z == 0) {
        k = 1;
        shift = _lo0bits(&u[1]);
        b->wds = 1;
        shift += 32;
        b->x[0] = u[1];
    } else {
        shift = _lo0bits(&u[0]);
        if (shift != 0) {
            b->x[0] = u[0] | (u[1] << (32 - shift));
            u[1] >>= shift;
        } else {
            b->x[0] = u[0];
        }

        k = (u[1] != 0) ? 2 : 1;
        b->x[1] = u[1];
        b->wds = k;
    }

    if (exp != 0) {
        *e = exp + (shift - 0x433);
        *bits = 0x35 - shift;
    } else {
        *e = shift - 0x432;
        *bits = (k << 5) - _hi0bits(b->x[k - 1]);
    }

    return b;
}
