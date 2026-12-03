/* @orig func_00114238 0x00114238 */
#include "ps2types.h"

extern f32 D_001E6BA4;

/*
 * func_00114238: __ieee754_logf
 * Computes the natural logarithm of a single-precision floating point number.
 * Standard fdlibm / newlib single-precision logf implementation.
 */
f32 __ieee754_logf(f32 x) {
    union {
        f32 f;
        s32 i;
        u32 u;
    } ux;
    s32 hx;
    s32 k;
    u32 i, j;
    f32 f, s, z, R, w, dk;

    ux.f = x;
    hx = ux.i;
    k = 0;

    if (hx < 0x00800000) { /* x < 2**-126 */
        if ((hx & 0x7fffffff) == 0) {
            return D_001E6BA4; /* -two25/zero = -infinity */
        }
        if (hx < 0) {
            { volatile f32 z = x - x, zero = 0.0f; return z / zero; }   /* runtime div.s 0/0 (log(-#)) */
        }
        k -= 25;
        x *= 33554432.0f; /* subnormal: scale up by 2**25 */
        ux.f = x;
        hx = ux.i;
    }

    if (hx > 0x7f7fffff) {
        return x + x; /* NaN or Inf */
    }

    k += (hx >> 23) - 127;
    i = (u32)hx & 0x007fffff;
    i = (i + 0x4afb20) & 0x00800000;
    hx = (hx & 0x007fffff) | (i ^ 0x3f800000);
    k += (s32)i >> 23;

    ux.i = hx;
    f = ux.f - 1.0f;

    if (((u32)(hx & 0x007fffff) + 0xf & 0x007fffff) < 0x10) {
        /* |f| < 2**-20 */
        if (f == 0.0f) {
            if (k == 0) {
                return 0.0f;
            }
            dk = (f32)k;
            return dk * 0.69313812255859375f + dk * 9.0580006194068119e-6f;
        }
        R = f * f * (0.5f - 0.3333333432674408f * f);
        if (k == 0) {
            return f - R;
        }
        dk = (f32)k;
        return dk * 0.69313812255859375f - ((R - dk * 9.0580006194068119e-6f) - f);
    }

    s = f / (2.0f + f);
    dk = (f32)k;
    z = s * s;
    w = z * z;
    /* Polynomial evaluation */
    R = w * (0.14798198640346527f + w * (0.18183572590351105f + w * 0.2857142984867096f)) + 0.6666666865348816f;
    R = z * (w * (w * (w * 0.14798198640346527f + 0.18183572590351105f) + 0.2857142984867096f) + 0.6666666865348816f) +
        w * (w * (w * 0.15313838422298431f + 0.2222219854593277f) + 0.4000000059604645f);

    /* Check if in range around sqrt(2)/2 .. sqrt(2) */
    j = (u32)(hx & 0x007fffff);
    if ((s32)((j - 0x0030a3d0) | (0x0035c288 - j)) > 0) {
        w = f * 0.5f * f;
        if (k == 0) {
            return f - (w - s * (w + R));
        }
        return dk * 0.69313812255859375f - ((w - (s * (w + R) + dk * 9.0580006194068119e-6f)) - f);
    }

    if (k == 0) {
        return f - s * (f - R);
    }
    return dk * 0.69313812255859375f - ((s * (f - R) - dk * 9.0580006194068119e-6f) - f);
}
