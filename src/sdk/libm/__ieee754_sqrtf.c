/* @orig func_00114940 0x00114940 */
#include "ps2types.h"

/*
 * func_00114940 - __ieee754_sqrtf
 *
 * Software IEEE-754 single-precision square root implementation.
 * Handles NaN, infinity, negative values, subnormals, and performs
 * bitwise digit-by-digit square root computation.
 */
f32 __ieee754_sqrtf(f32 x) {
    union {
        f32 f;
        s32 i;
        u32 u;
    } val, res;

    val.f = x;
    s32 ix = val.i;

    /* Check for NaN or Inf */
    if ((val.u & 0x7f800000) == 0x7f800000) {
        return x * x + x;
    }

    s32 m = ix >> 23;

    /* Check for <= 0 */
    if (ix <= 0) {
        if ((ix & 0x7fffffff) == 0) {
            return x; /* +-0 */
        }
        if (ix < 0) {
            { volatile f32 z = x - x; return z / z; }   /* runtime div.s 0/0 (= +FLT_MAX on the EE); GCC folds the plain expression to 1.0 */
        }
    }

    /* Subnormal number */
    if (m == 0) {
        s32 i = 0;
        if ((ix & 0x00800000) == 0) {
            do {
                ix <<= 1;
                i++;
            } while ((ix & 0x00800000) == 0);
            m = 1 - i;
        } else {
            m = 1;
        }
    }

    m -= 0x7f;
    ix = (ix & 0x007fffff) | 0x00800000;
    if (m & 1) {
        ix += ix;
    }
    m >>= 1;
    ix += ix;

    s32 q = 0;
    s32 s = 0;
    u32 r = 0x01000000;

    while (r != 0) {
        s32 t = s + r;
        if (t <= ix) {
            s = t + r;
            ix -= t;
            q += r;
        }
        ix <<= 1;
        r >>= 1;
    }

    if (ix != 0) {
        q += (q & 1);
    }

    ix = (q >> 1) + 0x3f000000;
    ix += (m << 23);

    res.i = ix;
    return res.f;
}
