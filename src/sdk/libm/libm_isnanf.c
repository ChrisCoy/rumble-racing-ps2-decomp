/* @orig func_00115E30 0x00115E30 */
#include "ps2types.h"

/* Returns 1 if x is NaN (IEEE 754 single-precision), 0 otherwise. */
u32 libm_isnanf(f32 x) {
    union {
        f32 f;
        u32 u;
    } bits;
    u32 abs_bits;
    u32 diff;

    bits.f = x;
    abs_bits = bits.u & 0x7fffffffu;
    diff = 0x7f800000u - abs_bits;
    return diff >> 31;
}
