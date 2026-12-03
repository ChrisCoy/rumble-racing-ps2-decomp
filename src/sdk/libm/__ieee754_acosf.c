/* @orig func_00113818 0x00113818 */
#include "ps2types.h"

extern f32 __ieee754_sqrtf(f32); /* func_00114940 */

/*
 * func_00113818: __ieee754_acosf (Single-precision arccosine)
 * Computes acos(x) for single-precision IEEE 754 floats.
 * Uses rational polynomial approximation with reduction formulas
 * based on FDLIBM / standard IEEE-754 math library implementation.
 */
f32 __ieee754_acosf(f32 x) {
    static const f32 one = 1.0f;
    static const f32 pi = 3.1415925026e+00f;       /* 0x40490fda */
    static const f32 pio2_hi = 1.5707962513e+00f;  /* 0x3fc90fda */
    static const f32 pio2_lo = 7.5497894109e-08f;  /* 0x33a22168 */
    static const f32 pS0 = 1.6666667163e-01f;      /* 0x3e2aaabb */
    static const f32 pS1 = -3.2556581497e-01f;     /* 0xbea6b090 */
    static const f32 pS2 = 2.0121252537e-01f;      /* 0x3e4e0aa8 */
    static const f32 pS3 = -4.0055535734e-02f;     /* 0xbd241146 */
    static const f32 pS4 = 7.9153501429e-04f;      /* 0x3a4f7f04 */
    static const f32 pS5 = 3.4793309169e-05f;      /* 0x3811ef08 */
    static const f32 qS1 = -2.4033949375e+00f;     /* 0xc019d139 */
    static const f32 qS2 = 2.0209457874e+00f;      /* 0x4001572d */
    static const f32 qS3 = -6.8828397989e-01f;     /* 0xbf303361 */
    static const f32 qS4 = 7.7038154006e-02f;      /* 0x3d9dc62e */

    f32 z, p, q, r, w, s, c, df;
    s32 hx, ix;

    union {
        f32 f;
        s32 i;
        u32 u;
    } u;

    u.f = x;
    hx = u.i;
    ix = hx & 0x7fffffff;

    /* |x| == 1.0 */
    if (ix == 0x3f800000) {
        if (hx > 0) {
            return 0.0f;
        } else {
            return 3.1415927410e+00f; /* 0x40490fdb */
        }
    }

    /* |x| > 1.0 */
    if (ix > 0x3f800000) {
        { volatile f32 z = x - x; return z / z; }   /* runtime div.s 0/0 (GCC would fold it to 1.0) */
    }

    /* |x| < 0.5 */
    if (ix < 0x3f000000) {
        if (ix <= 0x23000000) {
            return 1.5707963705e+00f; /* 0x3fc90fdb */
        }
        z = x * x;
        p = z * (pS0 + z * (pS1 + z * (pS2 + z * (pS3 + z * (pS4 + z * pS5)))));
        q = one + z * (qS1 + z * (qS2 + z * (qS3 + z * qS4)));
        r = p / q;
        return pio2_hi - (x - (pio2_lo - x * r));
    }

    /* x < -0.5 */
    if (hx < 0) {
        z = (one + x) * 0.5f;
        p = z * (pS0 + z * (pS1 + z * (pS2 + z * (pS3 + z * (pS4 + z * pS5)))));
        q = one + z * (qS1 + z * (qS2 + z * (qS3 + z * qS4)));
        s = __ieee754_sqrtf(z);
        r = p / q;
        w = r * s - pio2_lo;
        return pi - 2.0f * (s + w);
    }

    /* x > 0.5 */
    z = (one - x) * 0.5f;
    s = __ieee754_sqrtf(z);
    u.f = s;
    u.u &= 0xfffff000;
    df = u.f;
    c = (z - df * df) / (s + df);
    p = z * (pS0 + z * (pS1 + z * (pS2 + z * (pS3 + z * (pS4 + z * pS5)))));
    q = one + z * (qS1 + z * (qS2 + z * (qS3 + z * qS4)));
    r = p / q;
    w = r * s + c;
    return 2.0f * (df + w);
}
