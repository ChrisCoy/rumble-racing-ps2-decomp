/* @orig func_00115E58 0x00115E58 */
#include "ps2types.h"

extern f32 libm_copysignf(f32, f32);

/*
 * func_00115E58:
 * Standard math library scalbnf(x, n) / ldexpf implementation for single-precision float.
 * Multiplies float by 2^n handling subnormal numbers, overflow, and underflow.
 */
f32 scalbnf(s32 n, f32 x) {
    union {
        f32 f;
        u32 u;
        s32 s;
    } val, scale, c1, c2;
    s32 k;

    val.f = x;
    k = (s32)(val.u & 0x7f800000) >> 23;

    if (k == 0) {
        if ((val.u & 0x7fffffff) == 0) {
            return val.f;
        }
        /* Subnormal x: multiply by 2^25 (0x4c000000) */
        c1.u = 0x4c000000;
        val.f = val.f * c1.f;
        k = ((s32)(val.u & 0x7f800000) >> 23) - 25;
        if (n < -50000) {
            c2.u = 0x0da24260; /* ~1e-30f */
            return val.f * c2.f;
        }
    }

    if (k == 0xff) {
        return val.f + val.f; /* NaN or Inf */
    }

    k = (s32)((u32)k + (u32)n);

    if (k < 0xff) {
        if (k > 0) {
            val.u = (val.u & 0x807fffff) | ((u32)k << 23);
            return val.f;
        }
        if (k >= -24) {
            val.u = (val.u & 0x807fffff) | ((u32)(k + 25) << 23);
            c1.u = 0x33000000; /* 2^-25 */
            return val.f * c1.f;
        }
        if (n <= 50000) {
            scale.u = 0x0da24260; /* ~1e-30f (underflow) */
            return libm_copysignf(scale.f, val.f) * scale.f;
        }
    }

    scale.u = 0x7149f2ca; /* ~1e+30f (overflow) */
    return libm_copysignf(scale.f, val.f) * scale.f;
}
