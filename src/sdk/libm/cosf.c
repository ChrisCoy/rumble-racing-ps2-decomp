/* @orig func_00115C40 0x00115C40 */
#include "ps2types.h"

// Forward declarations of callees
// func_00114560: range reduction helper (rem_pio2f): x in $f12, out_y in $a0, returns quadrant n
extern s32 __ieee754_rem_pio2f(f32 x, f32 *y); /* func_00114560 */
// func_00114A78: kernel_cosf(f32 x, f32 y)
extern f32 __kernel_cosf(f32 x, f32 y); /* func_00114A78 */
// func_00115520: kernel_sinf(f32 x, f32 y, s32 iy)
extern f32 __kernel_sinf(f32 x, f32 y, s32 iy); /* func_00115520 */

/*
 * func_00115C40: Single-precision cosine (cosf)
 * Standard fdlibm / Metrowerks implementation:
 * - If |x| < pi/4 (0x3f490fd8), returns kernel_cosf(x, 0.0f)
 * - If |x| >= infinity/NaN (0x7f800000), returns x - x (NaN)
 * - Otherwise reduces argument via rem_pio2f and evaluates kernel_sinf or kernel_cosf
 *   depending on the quadrant (n & 3).
 */
f32 cosf(f32 x) {
    union {
        f32 f;
        u32 u;
    } conv;
    u32 ix;
    f32 y[2];
    s32 n;

    conv.f = x;
    ix = conv.u & 0x7fffffff;

    // |x| ~< pi/4
    if (ix <= 0x3f490fd8) {
        return __kernel_cosf(x, 0.0f);
    }

    // |x| >= infinity or NaN
    if (ix > 0x7f7fffff) {
        return x - x;
    }

    // Argument reduction
    n = __ieee754_rem_pio2f(x, y);
    switch (n & 3) {
        case 0:
            return __kernel_cosf(y[0], y[1]);
        case 1:
            return -__kernel_sinf(y[0], y[1], 1);
        case 2:
            return -__kernel_cosf(y[0], y[1]);
        default:
            return __kernel_sinf(y[0], y[1], 1);
    }
}
