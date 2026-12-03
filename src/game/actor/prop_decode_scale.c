#include "ps2types.h"

extern s32 math_rand_next_a(void); /* func_00127ED0 */

/*
 * Decodes a 12-bit fixed-point prop scale (1/4096).
 * Negative inputs encode a random jitter amplitude around 1.0:
 *   1.0 + ((-val * 2) / 4096.0) * (rand[0, 1) - 0.5).
 */
f32 prop_decode_scale(s32 raw_scale)
{
    union {
        u32 u;
        f32 f;
    } rand_conv;
    f32 amp;
    f32 rand_val;

    if (raw_scale < 0) {
        amp = (f32)(-raw_scale << 1) * 0.000244140625f;
        rand_conv.u = ((u32)math_rand_next_a() & 0x007FFFFF) | 0x3F800000;
        rand_val = (rand_conv.f - 1.0f) - 0.5f;
        return 1.0f + (amp * rand_val);
    }

    return (f32)raw_scale * 0.000244140625f;
}
