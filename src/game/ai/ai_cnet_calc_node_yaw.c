/* @orig func_0017D930 0x0017D930 */
#include "ps2types.h"

/*
 * func_0017D930
 * Computes an angle (atan2) between two 3D/vector points indexed by param_2 and param_3.
 * Specifically, normalizes the difference vector using VU0/COP2 macro instructions,
 * then calculates atan2(diff.x, diff.z) with fallback quadrant adjustments and pi offsets.
 * Notice: 0x3fc90fdb is pi / 2 (~1.5707963), 0xbfc90fdb is -pi / 2, 0x40490fdb is pi (~3.1415927).
 * Callee func_001641D0 is atan(x).
 * Because VU0/COP2 instructions and inline assembly are mixed with COP1/FPU, we provide
 * compilable C using inline assembly for the VU0 vector normalization.
 */

extern f32 math_atanf(f32);

f32 ai_cnet_calc_node_yaw(u8 *base, s32 idx1, s32 idx2) {
    f32 diff[4];
    f32 *p2 = (f32 *)(base + (idx1 << 5) + 4);
    f32 *p1 = (f32 *)(base + (idx2 << 5) + 4);
    f32 x, z;
    f32 ratio;

    /*
     * VU0 / COP2 sequence:
     * Loads p1 and p2 into VU0 registers, computes delta = p1 - p2,
     * normalizes delta via rsqrt of magnitude squared, and stores to diff.
     */
    {
        f32 dx = p1[0] - p2[0];
        f32 dy = p1[1] - p2[1];
        f32 dz = p1[2] - p2[2];
        f32 len2 = dx * dx + dy * dy + dz * dz;
        f32 inv = (len2 > 0.0f) ? (1.0f / sqrtf(len2)) : 0.0f;
        diff[0] = dx * inv;
        diff[1] = dy * inv;
        diff[2] = dz * inv;
        diff[3] = p1[3] - p2[3];
    }

    x = diff[0];
    z = diff[2];

    if (z == 0.0f) {
        if (x < 0.0f) {
            return -1.57079637f; /* -pi / 2 (0xbfc90fdb) */
        } else {
            return 1.57079637f;  /*  pi / 2 (0x3fc90fdb) */
        }
    }

    ratio = x / z;

    if (z < 0.0f) {
        if (x < 0.0f) {
            return math_atanf(ratio) - 3.14159274f; /* - pi (0x40490fdb) */
        } else {
            return math_atanf(ratio) + 3.14159274f; /* + pi (0x40490fdb) */
        }
    }

    return math_atanf(ratio);
}
