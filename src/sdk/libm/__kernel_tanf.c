/* @orig func_00115628 0x00115628 */
#include "ps2types.h"

/*
 * func_00115628 (address 0x00115628, original name: __kernel_tanf)
 * Kernel tangent / cotangent approximation function (fdlibm / Cephes style).
 * Takes x ($f12), y ($f13), and iy ($a0).
 */

extern f32 libm_fabsf(f32 x);

extern f32 D_001E6FC8[];

f32 __kernel_tanf(f32 x, f32 y, s32 iy) {
    u32 hx;
    u32 ix;
    f32 z;
    f32 r;
    f32 v;
    f32 w;
    f32 t;

    union {
        f32 f;
        u32 i;
    } u_x, u_w, u_t;

    u_x.f = x;
    hx = u_x.i;
    ix = hx & 0x7fffffff;

    if (ix > 0x317fffff || (s32)x != 0) {
        if (ix <= 0x3f2ca13f) {
            z = x * x;
        } else {
            if ((s32)hx < 0) {
                x = -x;
                y = -y;
            }
            u_t.i = 0x3f490fda; /* pi/4 */
            x = (u_t.f - x) + ((f32)3.7748947e-08 - y); /* 0x33222168 */
            y = 0.0f;
            z = x * x;
        }

        r = z * z;
        w = D_001E6FC8[12] * r;
        v = D_001E6FC8[11] * r;
        w = (D_001E6FC8[10] + w) * r;
        v = (D_001E6FC8[9] + v) * r;
        w = (D_001E6FC8[8] + w) * r;
        v = (D_001E6FC8[7] + v) * r;
        w = (D_001E6FC8[6] + w) * r;
        v = (D_001E6FC8[5] + v) * r;
        w = (D_001E6FC8[4] + w) * r;
        v = (D_001E6FC8[3] + v) * r;
        w = (D_001E6FC8[2] + w) * z;
        v = (D_001E6FC8[1] + v) + w;
        v = (y + (z * (x * v))) * z;
        v = (y + v) + (D_001E6FC8[0] * (z * x));

        if (ix > 0x3f2ca13f) {
            f32 a = (f32)iy;
            f32 s = 1.0f - (f32)(((s32)hx >> 30) & 2);
            w = x + v;
            t = (w * w) / (w + a);
            t = a - ((x - (t - v)) * 2.0f);
            return s * t;
        }

        w = x + v;
        if (iy == 1) {
            return w;
        }

        u_w.f = w;
        u_w.i &= 0xfffff000;
        t = -1.0f / w;              /* a = -1/w, kept at full precision (0x115868 -> $a0) */
        u_t.f = t;
        u_t.i &= 0xfffff000;        /* t = a with the low 12 bits cleared */

        /* fdlibm: t + a*(s + t*v), s = 1 + t*z, v = r - (z - x): the outer product uses the FULL a */
        return u_t.f + t * ((u_t.f * u_w.f + 1.0f) + u_t.f * (v - (u_w.f - x)));
    }

    if ((ix | (iy + 1)) == 0) {
        return 1.0f / libm_fabsf(x);
    }

    if (iy == 1) {
        return x;
    }

    return -1.0f / x;
}
