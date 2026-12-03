/* @orig func_001160A8 0x001160A8 */
#include "ps2types.h"

/* Forward declarations */
f32 tanf(f32 x);
extern s32 __ieee754_rem_pio2f(f32 x, f32 *y); /* func_00114560 */
extern f32 __kernel_tanf(f32 x, f32 y, s32 sign); /* func_00115628 */

/*
 * tanf (0x001160A8)
 * Single-precision tangent function.
 * Handles range reduction using func_00114560 (__rem_pio2f) if |x| >= pi/4 (0x3f490fda),
 * checks for infinity/NaN (|x| > 0x7f7fffff), and evaluates the polynomial / rational approximation via func_00115628.
 */
f32 tanf(f32 x) {
    union {
        f32 f;
        u32 u;
    } conv;
    u32 abs_bits;
    f32 y[2];
    s32 sign;

    conv.f = x;
    abs_bits = conv.u & 0x7fffffff;

    if (abs_bits <= 0x3f490fda) {
        y[1] = 0.0f;
        sign = 1;
        return __kernel_tanf(x, y[1], sign);
    }

    if (abs_bits > 0x7f7fffff) {
        return x - x;
    }

    sign = 1 - ((__ieee754_rem_pio2f(x, y) & 1) << 1);
    return __kernel_tanf(y[0], y[1], sign);
}
