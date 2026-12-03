/* @orig func_0011F088 0x0011F088 */
#include "ps2types.h"

/*
 * Decodes two double-precision floating-point numbers into intermediate
 * representations, performs software division, rounds the result,
 * and encodes the final double back.
 */

struct DecodedDouble {
    u32 type;       /* 0x00: NaN / Inf / Zero / Normal tag */
    u32 sign;       /* 0x04 */
    s32 exp;        /* 0x08 */
    u32 pad0c;      /* 0x0C */
    u64 mantissa;   /* 0x10 */
    u64 pad18;      /* 0x18 */
};

extern void __unpack_d(u64 *src, struct DecodedDouble *dst); /* func_0011EA40 */
extern u64  __pack_d(const void *src);   /* __pack_d: soft-double bits in $v0 */

u64 dpdiv(u64 a, u64 b) {   /* soft-float __divdf3: double bits in $v0 */
    u64 val_a = a;
    u64 val_b = b;
    struct DecodedDouble num;
    struct DecodedDouble den;
    struct DecodedDouble *result_ptr;

    __unpack_d(&val_a, &num);
    __unpack_d(&val_b, &den);

    result_ptr = &num;

    if (num.type < 2) {
        return __pack_d(&num);
    }

    if (den.type < 2) {
        return __pack_d(&den);
    }

    num.sign ^= den.sign;

    if (num.type == 4 || num.type == 2) {
        if (num.type == den.type) {
            result_ptr = (struct DecodedDouble *)0x001FD080;
        }
    } else if (den.type == 4) {
        num.mantissa = 0;
        num.exp = 0;
    } else if (den.type == 2) {
        num.type = 4;
    } else {
        u64 rem;
        u64 den_m;
        u64 bit;
        u64 quot;

        num.exp -= den.exp;
        rem = num.mantissa;
        den_m = den.mantissa;

        if (rem < den_m) {
            num.exp--;
            rem <<= 1;
        }

        bit = 0x1000000000000000ULL;
        quot = 0;

        do {
            if (rem >= den_m) {
                quot |= bit;
                rem -= den_m;
            }
            bit >>= 1;
            rem <<= 1;
        } while (bit != 0);

        if ((quot & 0xFF) == 0x80) {
            if ((quot & 0x100) != 0 || rem != 0) {
                quot += 0x80;
            }
        }

        num.mantissa = quot;
    }

    return __pack_d(result_ptr);
}
