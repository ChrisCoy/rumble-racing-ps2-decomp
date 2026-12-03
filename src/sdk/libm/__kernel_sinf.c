/* @orig func_00115520 0x00115520 */
#include "ps2types.h"

/*
 * func_00115520 (__kernel_sinf)
 *
 * Computes kernel sine approximation using polynomial expansion (fdlibm / newlib style).
 * Parameters:
 *   $f12: x (float)
 *   $f13: y (float) - correction / tail term
 *   $a0 ($a1): iy (int) - flag indicating whether y is non-zero
 */
f32 __kernel_sinf(f32 x, f32 y, s32 iy) {
    union {
        f32 f;
        u32 u;
    } u;
    u32 ix;
    f32 z, r, v, w;

    u.f = x;
    ix = u.u & 0x7fffffff;

    if (ix < 0x32000000) {
        if ((s32)x == 0) {
            return x;
        }
    }

    z = x * x;
    w = z * x;

    /* Polynomial coefficients for sin(x) */
    /* the library's own single-precision coefficients (0x2F2EC9D3, 0xB2D72F34, 0x3638EF1B: not the textbook
     * fdlibm decimals, which round to different floats) */
    r = z * (z * (z * (z * 0x1.5d93a6p-33f + -0x1.ae5e68p-26f) + 0x1.71de36p-19f) - 1.984126985e-4f);
    v = r + 8.333333333e-3f;

    if (iy != 0) {
        f32 c = 0.5f;
        f32 s = -0.1666666667f;
        return x - (((z * (y * c - w * v) - y) - w * s));
    }

    return x + w * (z * v - 0.1666666667f);
}
