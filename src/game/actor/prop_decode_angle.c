#include "ps2types.h"

extern s32 math_rand_next_a(void); /* func_00127ED0 */

/*
 * Decodes a 1/16-degree prop angle into radians.
 * Negative inputs return a uniformly random angle in [0, 2*pi).
 */
f32 prop_decode_angle(s32 raw_angle)
{
    if (raw_angle < 0) {
        union { u32 u; f32 f; } r, two_pi;
        r.u = ((u32)math_rand_next_a() & 0x007fffffu) | 0x3f800000u;
        two_pi.u = 0x40c90fdbu; /* 2*pi */
        return two_pi.f * (r.f - 1.0f);
    } else {
        union { u32 u; f32 f; } deg2rad;
        f32 degrees = 0.0625f * (f32)raw_angle;
        deg2rad.u = 0x3c8efa35u; /* pi / 180 */
        return deg2rad.f * degrees;
    }
}
