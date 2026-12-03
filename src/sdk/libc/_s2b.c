/* @orig func_00119A58 0x00119A58 */
#include "ps2types.h"

/*
 * Struct representing a BigInt / Bignum structure allocated or modified by _s2b.
 * Offset 0x10 holds the length / word count, and 0x14 holds extra metadata / sign / exponent.
 */
struct BigInt {
    u8 pad[0x10];
    s32 len;
    s32 sign;
};

extern struct BigInt *_Balloc(void *ctx, s32 k);
extern struct BigInt *_multadd(void *ctx, struct BigInt *b, s32 base, s32 digit);

/*
 * func_00119A58 (original name: _s2b)
 * Converts a string of digits into a BigInt representation.
 * Computes allocation size index based on (nd + 8) / 9, initializes fields,
 * and processes digits in base 10.
 */
struct BigInt *_s2b(void *ctx, const char *s, s32 nd0, s32 nd, s32 sign) {
    s32 k;
    s32 x;
    s32 i;
    struct BigInt *b;
    const char *p;

    x = (nd + 8) / 9;
    k = 0;
    i = 1;
    if (i < x) {
        do {
            i <<= 1;
            k++;
        } while (i < x);
    }

    b = _Balloc(ctx, k);
    b->sign = sign;
    b->len = 1;

    i = 9;
    if (nd0 < 10) {
        p = s + 10;
    } else {
        p = s + 9;
        do {
            i++;
            b = _multadd(ctx, b, 10, *p - '0');
            p++;
        } while (i < nd0);
        p++;
    }

    if (i < nd) {
        s32 count = nd - i;
        do {
            b = _multadd(ctx, b, 10, *p - '0');
            p++;
            count--;
        } while (count != 0);
    }

    return b;
}
