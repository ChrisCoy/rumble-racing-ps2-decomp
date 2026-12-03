/* @orig func_00113FE8 0x00113FE8 */
#include "ps2types.h"

extern f32 D_001E6B70[];

/*
 * func_00113FE8 - IEEE 754 single-precision fmodf (__ieee754_fmodf)
 * Calculates the floating-point remainder of x / y.
 */
f32 __ieee754_fmodf(f32 x, f32 y) {
    union {
        f32 f;
        u32 i;
        s32 si;
    } ux, uy, res;

    s32 n, hx, hy, hz, ix, iy, sx, i;

    ux.f = x;
    uy.f = y;
    hx = ux.si;
    hy = uy.si;
    sx = hx & 0x80000000;
    hx ^= sx;
    hy &= 0x7fffffff;

    /* Purge off exception values */
    if (hy == 0 || hx > 0x7f7fffff || hy > 0x7f800000) {
        { volatile f32 z = x * y; return z / z; }   /* runtime div.s (GCC folds the plain form) */
    }
    if (hx < hy) {
        return x;
    }
    if (hx == hy) {
        return D_001E6B70[(u32)sx >> 31];
    }

    /* Determine ix = exponent of x */
    if (hx < 0x00800000) {
        ix = -126;
        for (i = hx << 8; i > 0; i <<= 1) {
            ix--;
        }
    } else {
        ix = (hx >> 23) - 127;
    }

    /* Determine iy = exponent of y */
    if (hy < 0x00800000) {
        iy = -126;
        for (i = hy << 8; i >= 0; i <<= 1) {
            iy--;
        }
    } else {
        iy = (hy >> 23) - 127;
    }

    /* Set up {hx, hy}, normalized so that the implicit/explicit 1 is at bit 23 */
    if (ix < -126) {
        hx <<= (-126 - ix);
    } else {
        hx = (hx & 0x007fffff) | 0x00800000;
    }

    if (iy < -126) {
        hy <<= (-126 - iy);
    } else {
        hy = (hy & 0x007fffff) | 0x00800000;
    }

    /* Fixed point division */
    n = ix - iy;
    while (n--) {
        hz = hx - hy;
        if (hz < 0) {
            hx <<= 1;
        } else {
            if (hz == 0) {
                return D_001E6B70[(u32)sx >> 31];
            }
            hx = hz << 1;
        }
    }

    hz = hx - hy;
    if (hz >= 0) {
        hx = hz;
    }

    /* Convert back to floating point and restore the sign */
    if (hx == 0) {
        return D_001E6B70[(u32)sx >> 31];
    }

    if (hx < 0x00800000) {
        do {
            hx <<= 1;
            iy--;
        } while (hx < 0x00800000);

        if (iy < -126) {
            hx >>= (-126 - iy);
        } else {
            hx = (hx - 0x00800000) | ((iy + 127) << 23);
        }
    } else {
        hx = (hx - 0x00800000) | ((iy + 127) << 23);
    }

    res.si = hx | sx;
    return res.f;
}
