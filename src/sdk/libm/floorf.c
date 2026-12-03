/* @orig func_00115D48 0x00115D48 */
#include "ps2types.h"

/*
 * func_00115D48 (floorf)
 * Standard IEEE-754 single-precision floor function implementation.
 * Performs bitwise manipulation on the float representation to round towards
 * negative infinity, raising inexact exception (via float addition with huge float)
 * when non-integral.
 */
f32 floorf(f32 x) {
    union {
        f32 f;
        s32 i;
        u32 u;
    } val;
    s32 j0;
    u32 i;
    volatile f32 temp;

    val.f = x;
    j0 = ((val.i >> 23) & 0xff) - 0x7f;

    if (j0 < 23) {
        if (j0 < 0) {
            /* Inexact check */
            temp = x + 1.0e30f; /* 0x7149f2ca */
            if (0.0f < temp) {
                if (val.i < 0) {
                    if ((val.u & 0x7fffffff) != 0) {
                        val.u = 0xbf800000; /* -1.0f */
                    }
                } else {
                    val.u = 0;
                }
            }
        } else {
            i = 0x007fffff >> j0;
            if ((val.u & i) == 0) {
                return x;
            }
            temp = x + 1.0e30f; /* 0x7149f2ca */
            if (0.0f < temp) {
                if (val.i < 0) {
                    val.u += 0x00800000 >> j0;
                }
                val.u &= ~i;
            }
        }
        return val.f;
    }

    if (j0 == 0x80) {
        return x + x; /* NaN or Inf */
    }

    return x;
}
