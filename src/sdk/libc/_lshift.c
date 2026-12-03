/* @orig func_0011A050 0x0011A050 */
#include "ps2types.h"

/*
 * Bigint structure layout (from newlib / gdtoa / dtoa implementations):
 * offset 0x00: struct Bigint *next;
 * offset 0x04: int k;
 * offset 0x08: int maxwds;
 * offset 0x0c: int sign;
 * offset 0x10: int wds;
 * offset 0x14: u32 x[];
 */
struct Bigint {
    struct Bigint *next;
    s32 k;
    s32 maxwds;
    s32 sign;
    s32 wds;
    u32 x[1];
};

struct Reent;

extern struct Bigint *_Balloc(struct Reent *reent, s32 k);
extern void _Bfree(struct Reent *reent, struct Bigint *block);

/*
 * func_0011A050 (_lshift)
 *
 * Left shifts a Bigint by shift bits. Allocates a new Bigint of sufficient size,
 * clears lower words for shifts >= 32, shifts remaining words across boundaries,
 * frees the original Bigint (via func_00119910 / Bfree), and returns the new Bigint.
 */
struct Bigint *_lshift(struct Reent *reent, struct Bigint *b, s32 shift) {
    s32 k;
    s32 wds;
    s32 z;
    s32 k1;
    s32 s;
    struct Bigint *b1;
    u32 *x;
    u32 *xe;
    u32 *x1;

    z = shift >> 5;
    wds = z + b->wds;
    k = b->k;
    k1 = b->maxwds;

    while (k1 < wds + 1) {
        k1 <<= 1;
        k++;
    }

    s = shift & 0x1f;
    x = b->x;

    b1 = _Balloc(reent, k);
    x1 = b1->x;

    if (z > 0) {
        s32 i = z;
        do {
            *x1++ = 0;
        } while (--i != 0);
    }

    xe = x + b->wds;

    if (s == 0) {
        do {
            *x1++ = *x++;
        } while (x < xe);
    } else {
        u32 carry = 0;
        s32 s1 = 32 - s;
        do {
            u32 cur = *x;
            *x1++ = (cur << s) | carry;
            carry = *x++ >> s1;
        } while (x < xe);

        wds += 1;
        if (carry != 0) {
            wds += 1;
        }
        *x1 = carry;
        wds -= 1;
    }

    b1->wds = wds;
    _Bfree(reent, b);
    return b1;
}
