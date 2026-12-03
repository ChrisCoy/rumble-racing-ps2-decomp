/* @orig func_001218D0 0x001218D0 */
#include "ps2types.h"

/*
 * func_001218D0: rotation matrix -> Euler angles (out_a = yaw, out_b = pitch, out_c = roll).
 *
 * m[] is a 3x4 float matrix (rows at +0x00, +0x10, +0x20). The atan2 pattern is inlined in the original:
 * x == 0 -> +-pi/2 by the sign of y, else atan(y / x) (func_001641D0) corrected by +-pi when x < 0.
 * func_00116230 is asin. The sin table at *(gp+0x954) (16384 entries) is indexed with 2607.5945*a + 4096
 * (cos(a) = sin(a + pi/2)), only its sign is used.
 * Quirk kept: with m[10] != 0, m[5] == 0 and m[1] == 0 the original stores $f22 unchanged, i.e. the
 * CALLER's value of that callee-saved register.
 */
extern f32 asinf(f32 x);   /* asinf */
extern f32 math_atanf(f32 x);   /* atanf */

#define PI_2 1.5707964f   /* 0x3FC90FDB */
#define PI   3.1415927f   /* 0x40490FDB */

static inline f32 atan2_x(f32 y, f32 x) {   /* caller guarantees x != 0 */
    f32 r = math_atanf(y / x);
    if (x < 0.0f) {
        return (y < 0.0f) ? r - PI : PI + r;
    }
    return r;
}

static inline f32 cos_sign_pi2(f32 a, f32 v) {
    const f32 *sin_tab = (const f32 *)GP32(0x954);
    s32 idx = (s32)(2607.5945f * a + 4096.0f);     /* 0x4522F983, 0x45800000 */
    return (v * sin_tab[idx & 0x3FFF] <= 0.0f) ? -PI_2 : PI_2;
}

void math_matrix_to_euler(const f32 *m, f32 *out_a, f32 *out_b, f32 *out_c) {
    f32 yaw, pitch, roll;

    {
        register f32 f22_in __asm__("$f22");             /* incoming $f22 (see quirk above) */
        __asm__ volatile("" : "=f"(f22_in));
        roll = f22_in;
    }

    if (m[10] != 0.0f) {
        yaw = atan2_x(m[8], m[10]);
        pitch = -asinf(m[9]);
        if (m[5] != 0.0f) {
            roll = atan2_x(m[1], m[5]);
        } else if (m[1] != 0.0f) {
            roll = cos_sign_pi2(pitch, m[1]);
        }
    } else if (m[8] == 0.0f) {
        pitch = (m[9] <= 0.0f) ? PI_2 : -PI_2;
        roll = 0.0f;
        if (m[0] == 0.0f) {
            yaw = (m[2] <= 0.0f) ? PI_2 : -PI_2;
        } else {
            yaw = -atan2_x(m[0], m[0]);   /* original divides m[0] by itself */
        }
    } else {
        pitch = -asinf(m[9]);
        yaw = cos_sign_pi2(pitch, m[8]);
        if (m[5] != 0.0f) {
            roll = atan2_x(m[1], m[5]);
        } else {
            roll = cos_sign_pi2(pitch, m[1]);
        }
    }
    *out_a = yaw;
    *out_c = roll;
    *out_b = pitch;
}
