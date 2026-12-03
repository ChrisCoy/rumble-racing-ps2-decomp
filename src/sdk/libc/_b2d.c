/* @orig func_0011A458 0x0011A458 */
#include "ps2types.h"

extern s32 _hi0bits(u32);

/*
 * func_0011A458 (_b2d)
 * Converts a big-integer / bignum representation into a 64-bit IEEE-754 double (as u64).
 * Extracts top bits, sets exponent (0x3FF), and shifts bits into place.
 */
u64 _b2d(void *bignum, s32 *pShift) {
    u32 *words = (u32 *)((u8 *)bignum + 0x14);
    s32 numWords = *(s32 *)((u8 *)bignum + 0x10);
    u32 *top = &words[numWords - 1];
    u32 w0 = *top;
    s32 lz = _hi0bits(w0);
    u32 hi, lo;

    *pShift = 32 - lz;

    if (lz < 11) {
        u32 w1 = 0;
        hi = (w0 >> (11 - lz)) | 0x3FF00000;
        if (words < top) {
            w1 = *(top - 1);
        }
        lo = (w0 << (lz + 21)) | (w1 >> (11 - lz));
    } else {
        u32 w1 = 0;
        if (words < top) {
            top--;
            w1 = *top;
        }

        s32 shift = lz - 11;
        if (shift == 0) {
            return ((u64)(w0 | 0x3FF00000) << 32) | (u64)w1;
        }

        hi = (w0 << shift) | (w1 >> (32 - shift)) | 0x3FF00000;
        u32 w2 = 0;
        if (words < top) {
            w2 = *(top - 1);
        }
        lo = (w1 << shift) | (w2 >> (32 - shift));
    }

    return ((u64)hi << 32) | (u64)lo;
}
