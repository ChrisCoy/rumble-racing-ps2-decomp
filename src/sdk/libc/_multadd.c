/* @orig func_00119940 0x00119940 */
#include "ps2types.h"

struct Reent;

struct Bigint {
    struct Bigint *next;
    s32 k;
    s32 maxwds;
    s32 sign;
    s32 wds;
    u32 x[1];
};

extern void memcpy(void *dest, const void *src, u32 n);
extern struct Bigint *_Balloc(struct Reent *reent, s32 k);
extern void _Bfree(struct Reent *reent, struct Bigint *block);

/*
 * func_00119940 (_multadd)
 * Multiplies a Bigint by an integer scalar `mul` and adds an integer `add`.
 * Handles digit-by-digit propagation and reallocates the Bigint if an overflow carry occurs.
 */
struct Bigint *_multadd(struct Reent *reent, struct Bigint *b, u32 mul, u32 add) {
    s32 i = 0;
    u32 *p = b->x;
    s32 wds = b->wds;

    do {
        u32 cur = *p;
        u32 prod_lo = (cur & 0xffff) * mul + add;
        u32 prod_hi = (cur >> 16) * mul + (prod_lo >> 16);
        add = prod_hi >> 16;
        *p++ = (prod_hi << 16) + (prod_lo & 0xffff);
        i++;
    } while (i < wds);

    if (add != 0) {
        if (wds >= b->maxwds) {
            struct Bigint *new_b = _Balloc(reent, b->k + 1);
            memcpy(&new_b->sign, &b->sign, (b->wds * 4) + 8);
            _Bfree(reent, b);
            b = new_b;
        }
        b->x[wds] = add;
        b->wds = wds + 1;
    }

    return b;
}
