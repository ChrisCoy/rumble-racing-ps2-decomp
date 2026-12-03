/* @orig func_001747B0 0x001747B0 */
#include "ps2types.h"

/*
 * Callees
 */
extern f32 math_atanf(f32);
extern f32 math_angle_diff(f32, f32);

/*
 * func_001747B0:
 * Computes an angle / heading from two 3D/4D vectors (param_2 - param_3),
 * normalizes the difference vector (optionally storing the length if param_4 != NULL),
 * computes atan2-like angle (using func_001641D0 as atan approximation) based on x and z,
 * negates it, and optionally wraps/adjusts the angle relative to param_1 via func_00175710.
 */
f32 math_calc_heading_diff(f32 param_1, f32 *param_2, f32 *param_3, f32 *param_4) {
    f32 diff[4];
    f32 angle;
    f32 len;
    f32 z;
    f32 x;

    diff[0] = param_2[0] - param_3[0];
    diff[1] = param_2[1] - param_3[1];
    diff[2] = param_2[2] - param_3[2];
    diff[3] = param_2[3] - param_3[3];

    if (param_4 != NULL) {
        len = __builtin_sqrtf((diff[0] * diff[0] + diff[1] * diff[1]) + diff[2] * diff[2]);
        *param_4 = len;
        if (len > 1.0e-6f) {
            f32 inv_len = 1.0f / *param_4;
            diff[0] *= inv_len;
            diff[1] *= inv_len;
            diff[2] *= inv_len;
        }
    } else {
        f32 dot = diff[0] * diff[0] + diff[1] * diff[1] + diff[2] * diff[2];
        f32 inv_len = 1.0f / __builtin_sqrtf(dot);
        diff[0] *= inv_len;
        diff[1] *= inv_len;
        diff[2] *= inv_len;
    }

    z = diff[2];
    x = diff[0];

    if (z == 0.0f) {
        if (x < 0.0f) {
            angle = -1.57079637f; /* -PI/2 (0xbfc90fdb) */
        } else {
            angle = 1.57079637f;  /* PI/2  (0x3fc90fdb) */
        }
    } else {
        f32 ratio = x / z;
        if (z < 0.0f) {
            if (x < 0.0f) {
                angle = math_atanf(ratio) - 3.14159274f; /* -PI (0x40490fdb) */
            } else {
                angle = math_atanf(ratio) + 3.14159274f; /* +PI (0x40490fdb) */
            }
        } else {
            angle = math_atanf(ratio);
        }
    }

    angle = -angle;

    if (param_1 != 0.0f) {
        angle = math_angle_diff(angle, param_1);
    }

    return angle;
}
