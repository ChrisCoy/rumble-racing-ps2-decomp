/* @orig func_00114A78 0x00114A78 */
#include "ps2types.h"

/*
 * func_00114A78 (__kernel_cosf)
 *
 * Computes cosine approximation for float inputs using a polynomial Taylor-like series.
 * param_1: x (in $f12)
 * param_2: y (in $f13, tail of double-precision reduced argument)
 */

static const f32 C1 = 4.1666667908e-02f; /* 0x3d2aaaab */
static const f32 C2 = -1.3888889225e-03f; /* 0xbab60b61 */
static const f32 C3 = 2.4801587642e-05f; /* 0x37d00d01 */
static const f32 C4 = -2.7557314299e-07f; /* 0xb493f27c */
static const f32 C5 = 2.0875723372e-09f; /* 0x310f74f6 */
static const f32 C6 = -1.1359647598e-11f; /* 0xad47d74e */

f32 __kernel_cosf(f32 x, f32 y) {
    union {
        f32 f;
        u32 i;
    } u, q;
    u32 ix;
    f32 z, r, w;

    u.f = x;
    ix = u.i & 0x7fffffff;

    /* if |x| < 2**-27 */
    if (ix <= 0x31ffffff) {
        if ((s32)x == 0) {
            return 1.0f;
        }
    }

    z = x * x;
    r = z * (C1 + z * (C2 + z * (C3 + z * (C4 + z * (C5 + z * C6)))));

    if (ix <= 0x3e999999) { /* |x| <= 0.3 */
        return 1.0f - (0.5f * z - (z * r - x * y));
    } else {
        if (ix > 0x3f480000) { /* |x| > 0.78125 */
            q.i = 0x3e900000;  /* 0.28125f */
        } else {
            q.i = ix - 0x01000000;
        }
        w = 0.5f * z;
        return (1.0f - q.f) - ((w - q.f) - (z * r - x * y));
    }
}
