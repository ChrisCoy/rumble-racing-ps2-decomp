/* @orig func_00119F50 0x00119F50 */
#include "ps2types.h"

struct Reent;
struct Bigint;

extern void _Bfree(struct Reent *reent, struct Bigint *block);
extern struct Bigint *_multadd(struct Reent *reent, struct Bigint *b, u32 m, u32 extra);
extern struct Bigint *_i2b(struct Reent *reent, s32 k);
extern struct Bigint *_multiply(struct Reent *reent, struct Bigint *a, struct Bigint *b);

extern u32 D_001E7248[];

/*
 * func_00119F50 (_pow5mult)
 * Multiplies a Bigint by 5^k.
 * Uses table D_001E7248 for powers 5^1..5^3, and cached power-of-5 Bigints
 * starting at offset 0x48 of the reent structure.
 */
struct Bigint *_pow5mult(struct Reent *reent, struct Bigint *b, s32 k) {
    struct Bigint *p5;
    struct Bigint *next;
    s32 rem;

    rem = k & 3;
    if (rem != 0) {
        b = _multadd(reent, b, D_001E7248[rem - 1], 0);
    }

    k >>= 2;
    if (k != 0) {
        p5 = *(struct Bigint **)((u8 *)reent + 0x48);
        if (p5 == NULL) {
            p5 = _i2b(reent, 0x271);
            *(struct Bigint **)((u8 *)reent + 0x48) = p5;
            *(struct Bigint **)p5 = NULL;
        }

        for (;;) {
            if (k & 1) {
                next = _multiply(reent, b, p5);
                _Bfree(reent, b);
                b = next;
            }

            k >>= 1;
            if (k == 0) {
                break;
            }

            next = *(struct Bigint **)p5;
            if (next == NULL) {
                next = _multiply(reent, p5, p5);
                *(struct Bigint **)p5 = next;
                *(struct Bigint **)next = NULL;
            }
            p5 = next;
        }
    }

    return b;
}
