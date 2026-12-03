/* @orig func_00115FB8 0x00115FB8 */
#include "ps2types.h"

// Forward declarations
extern f32 __kernel_sinf(f32 x, f32 y, s32 n); /* func_00115520 */
extern s32 __ieee754_rem_pio2f(f32 x, f32 *y); /* func_00114560 */
extern f32 __kernel_cosf(f32 x, f32 y); /* func_00114A78 */

/*
 * func_00115FB8: sinf (single-precision sine)
 * Calculates sin(x) using range reduction and polynomial approximation.
 */
f32 sinf(f32 x) {
    union {
        f32 f;
        u32 u;
    } conv;
    u32 ix;
    f32 y[2];
    s32 n;

    conv.f = x;
    ix = conv.u & 0x7FFFFFFF;

    // |x| <= pi/4 (~0.785398) -> 0x3F490FD8
    if (ix <= 0x3F490FD8) {
        return __kernel_sinf(x, 0.0f, 0);
    }

    // |x| < infinity/NaN (0x7F800000)
    if (ix <= 0x7F7FFFFF) {
        n = __ieee754_rem_pio2f(x, y);
        switch (n & 3) {
            case 0:
                return __kernel_sinf(y[0], y[1], 1);
            case 1:
                return __kernel_cosf(y[0], y[1]);
            case 2:
                return -__kernel_sinf(y[0], y[1], 1);
            default:
                return -__kernel_cosf(y[0], y[1]);
        }
    }

    // NaN or Inf: x - x produces NaN
    return x - x;
}
