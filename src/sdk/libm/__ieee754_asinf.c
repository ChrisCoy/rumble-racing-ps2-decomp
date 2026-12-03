/* @orig func_00113C48 0x00113C48 */
#include "ps2types.h"

// Original: __ieee754_asinf(float x)
// Standard IEEE 754 single-precision arcsine implementation (fdlibm / newlib / CodeWarrior math library)

extern f32 __ieee754_sqrtf(f32); // __ieee754_sqrtf
extern f32 libm_fabsf(f32); // fabsf

f32 __ieee754_asinf(f32 x) {
    static const f32 one = 1.0f;
    static const f32 huge = 1.0e+30f;
    static const f32 pio2_hi = 0x1.921fb40000000p+0f; // 0x3fc90fda
    static const f32 pio2_lo = 7.5497894109e-08f; // 0x33a22168
    static const f32 pio4_hi = 7.8539818525e-01f; // 0x3f490fdb

    // Polynomial coefficients for P(t) and Q(t)
    static const f32 p0 =  1.6666667163e-01f; // 0x3e2aaaab
    static const f32 p1 = -3.2556581497e-01f; // 0xbea6b090
    static const f32 p2 =  0x1.9c15500000000p-3f; // 0x3e4e0aa8
    static const f32 p3 = -4.0055535734e-02f; // 0xbd241146
    static const f32 p4 =  7.9153499100e-04f; // 0x3a4f7f04
    static const f32 p5 =  3.4793309896e-05f; // 0x3811ef08

    static const f32 q1 = -2.4033949375e+00f; // 0xc019d139
    static const f32 q2 =  2.0209457874e+00f; // 0x4001572d
    static const f32 q3 = -6.8828397989e-01f; // 0xbf303361
    static const f32 q4 =  7.7038154006e-02f; // 0x3d9dc62e

    f32 t, w, p, q, c, r, s;
    s32 hx, ix;

    union {
        f32 f;
        s32 i;
        u32 u;
    } u;

    u.f = x;
    hx = u.i;
    ix = hx & 0x7fffffff;

    if (ix == 0x3f800000) {
        // |x| == 1.0: asin(+-1) = +-pi/2
        return x * pio2_hi + x * pio2_lo;
    }

    if (ix > 0x3f800000) {
        // |x| > 1.0: NaN
        { volatile f32 z = x - x; return z / z; }   /* runtime div.s 0/0 (GCC would fold it to 1.0) */
    }

    if (ix < 0x3f000000) {
        // |x| < 0.5
        if (ix < 0x32000000) {
            // |x| < 2**-27
            if (huge + x > one) {
                return x; // return x with inexact flag if x != 0
            }
        }
        t = x * x;
        p = t * (p0 + t * (p1 + t * (p2 + t * (p3 + t * (p4 + t * p5)))));
        q = one + t * (q1 + t * (q2 + t * (q3 + t * q4)));
        w = p / q;
        return x + x * w;
    }

    // 1 > |x| >= 0.5
    w = libm_fabsf(x);
    w = (one - w) * 0.5f;
    t = w;
    p = t * (p0 + t * (p1 + t * (p2 + t * (p3 + t * (p4 + t * p5)))));
    q = one + t * (q1 + t * (q2 + t * (q3 + t * q4)));
    s = __ieee754_sqrtf(t);

    if (ix > 0x3f799999) { // |x| > 0.975
        w = p / q;
        t = pio2_hi - (2.0f * (s + s * w) - pio2_lo);
    } else {
        union {
            f32 f;
            u32 u;
        } uf;
        uf.f = s;
        uf.u &= 0xfffff000;
        w = uf.f;
        c = (t - w * w) / (s + w);
        r = p / q;
        p = 2.0f * s * r - (pio2_lo - 2.0f * c);
        q = pio4_hi - 2.0f * w;
        t = pio4_hi - (p - q);
    }

    if (hx > 0) {
        return t;
    }
    return -t;
}
