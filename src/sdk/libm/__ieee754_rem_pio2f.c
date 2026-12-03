/* @orig func_00114560 0x00114560 */
#include "ps2types.h"

/*
 * func_00114560: __ieee754_rem_pio2f
 *
 * Computes the remainder of x modulo pi/2, returning n = (x / (pi/2)) mod 4
 * and storing the remainder (y[0] + y[1]) in the output array y.
 * Standard fdlibm / newlib IEEE-754 float implementation.
 */

extern s32 __kernel_rem_pio2f(f32 *tx, f32 *y, s32 e0, s32 nx, s32 prec, const s32 *ipio2); /* func_00114BD0 */
extern f32 libm_fabsf(f32 x); /* func_00115D28 */

extern const u32 D_001E6EC0[];
extern const s32 D_001E6BA8[];

/* Constants used in fdlibm / Metrowerks __ieee754_rem_pio2f */
static const f32 pio2_1   =  1.5707855225e+00f; /* 0x3fc90f80 */
static const f32 pio2_1t  =  1.0804334124e-05f; /* 0x37354443 */
static const f32 pio2_2   =  1.0804273188e-05f; /* 0x37354400 */
static const f32 pio2_2t  =  0x1.0b46100000000p-34f; /* 0x2e85a308 */
static const f32 pio2_3   =  6.0770943833e-11f; /* 0x2e85a300 */
static const f32 pio2_3t  =  6.1232342629e-17f; /* 0x248d3132 */
static const f32 invpio2  =  0x1.45f3080000000p-1f; /* 0x3f22f984 */
static const f32 half     =  5.0000000000e-01f; /* 0x3f000000 */
static const f32 two8     =  2.5600000000e+02f; /* 0x43800000 */

s32 __ieee754_rem_pio2f(f32 x, f32 *y) {
    union {
        f32 f;
        s32 i;
        u32 u;
    } ux, uy;
    s32 hx, ix;
    s32 n, i, j;
    s32 e0;
    f32 z, w, t, c, tx[3];

    ux.f = x;
    hx = ux.i;
    ix = hx & 0x7fffffff;

    /* |x| < 3*pi/8 (0x3f490fd8) */
    if (ix <= 0x3f490fd8) {
        y[0] = x;
        y[1] = 0.0f;
        return 0;
    }

    /* |x| < 9*pi/8 (0x4016cbe3) */
    if (ix <= 0x4016cbe3) {
        if (hx > 0) {
            z = x - pio2_1;
            if ((ix & 0xfffffff0) == 0x3fc90fd0) {
                t = pio2_2t;
                w = z - pio2_2;
                y[0] = w - pio2_2t;
            } else {
                t = pio2_1t;
                y[0] = z - pio2_1t;
                w = z;
            }
            y[1] = (w - y[0]) - t;
            return 1;
        } else {
            z = x + pio2_1;
            if ((ix & 0xfffffff0) == 0x3fc90fd0) {
                t = pio2_2t;
                w = z + pio2_2;
                y[0] = w + pio2_2t;
            } else {
                t = pio2_1t;
                y[0] = z + pio2_1t;
                w = z;
            }
            y[1] = (w - y[0]) + t;
            return -1;
        }
    }

    /* |x| < 2^20*pi/2 (0x43490f80) */
    if (ix <= 0x43490f80) {
        f32 fn, r;
        t = libm_fabsf(x);
        fn = t * invpio2 + half;
        n = (s32)fn;
        fn = (f32)n;
        r = t - fn * pio2_1;
        w = fn * pio2_1t;
        j = ix >> 23;
        if (n < 32 && (ix & 0xffffff00) != D_001E6EC0[n - 1]) {
            y[0] = r - w;
        } else {
            y[0] = r - w;
            uy.f = y[0];
            i = j - ((uy.u >> 23) & 0xff);
            if (i >= 9) {
                t = r;
                w = fn * pio2_2;
                r = t - w;
                w = fn * pio2_2t - ((t - r) - w);
                y[0] = r - w;
                uy.f = y[0];
                i = j - ((uy.u >> 23) & 0xff);
                if (i >= 26) {
                    t = r;
                    w = fn * pio2_3;
                    r = t - w;
                    w = fn * pio2_3t - ((t - r) - w);
                    y[0] = r - w;
                }
            }
        }
        y[1] = (r - y[0]) - w;
        if (hx < 0) {
            y[0] = -y[0];
            y[1] = -y[1];
            return -n;
        }
        return n;
    }

    /* |x| >= 2^128 (NaN / Inf) */
    if (ix >= 0x7f800000) {
        y[0] = x - x;
        y[1] = x - x;
        return 0;
    }

    /* Large arguments: split x into base 2^8 digits and call __kernel_rem_pio2 */
    e0 = (ix >> 23) - 134;
    ix -= (e0 << 23);
    ux.u = ix;
    z = ux.f;

    for (i = 1; i >= 0; i--) {
        tx[1 - i] = (f32)(s32)z;
        z = (z - tx[1 - i]) * two8;
    }
    tx[2] = z;

    s32 nx = 3;
    if (tx[2] == 0.0f) {
        for (i = 2; i > 0; i--) {
            nx = i;
            if (tx[i - 1] != 0.0f) {
                break;
            }
        }
    }

    n = __kernel_rem_pio2f(tx, y, e0, nx, 2, D_001E6BA8);
    if (hx < 0) {
        y[0] = -y[0];
        y[1] = -y[1];
        return -n;
    }
    return n;
}
