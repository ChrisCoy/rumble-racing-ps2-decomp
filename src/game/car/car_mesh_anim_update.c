/* @orig func_0013EDE0 0x0013EDE0 */
#include "ps2types.h"

extern void car_mesh_update_base(f32 dt, void *a0, void *a1); /* func_0013DD00 */
extern void math_euler_to_matrix(f32 rx, f32 ry, f32 rz, f32 *mat_out); /* func_00121780 */

static inline void mat4_mul_v4(f32 *dst, const f32 *m, const f32 *v) {
    dst[0] = m[0] * v[0] + m[4] * v[1] + m[8]  * v[2] + m[12] * v[3];
    dst[1] = m[1] * v[0] + m[5] * v[1] + m[9]  * v[2] + m[13] * v[3];
    dst[2] = m[2] * v[0] + m[6] * v[1] + m[10] * v[2] + m[14] * v[3];
    dst[3] = m[3] * v[0] + m[7] * v[1] + m[11] * v[2] + m[15] * v[3];
}

void car_mesh_anim_update(f32 dt, void *a0, void *a1) {
    u8 *s1 = (u8 *)a0;
    u8 *s0 = (u8 *)a1;
    f32 f20;

    car_mesh_update_base(dt, s1, s0);
    f20 = *(f32 *)(s1 + 0x140) / *(f32 *)(*(u8 **)(s1 + 0x7c) + 4);

    if (*(s32 *)(s0 + 0x6e0) == 0) {
        if (*(s32 *)(s0 + 0x650) != 0) {
            f32 mat[16];
            f32 abs_rpm = (f20 < 0.0f) ? -f20 : f20;
            union { u32 u; f32 f; } c1, c2;
            c1.u = 0x3f490fdbu;
            c2.u = 0x4196cbe4u;
            *(f32 *)(s0 + 0x730) -= dt * (c1.f + c2.f * abs_rpm);
            math_euler_to_matrix(*(f32 *)(s0 + 0x730), 0.0f, 0.0f, mat);
            *(u128 *)(mat + 12) = *(u128 *)(s0 + 0x710);
            ps2_vmul_mat4x4((f32 *)(s0 + 0x5e0), (const f32 *)(*(u8 **)(s1 + 0x0c) + 0xa0), mat);
        }
    } else {
        if (*(s32 *)(s0 + 0x650) != 0 && *(s32 *)(s0 + 0x5d4) > 0) {
            if (*(s32 *)(s0 + 0x5d4) == 2) {
                f32 mat[16];
                f32 abs_rpm = (f20 < 0.0f) ? -f20 : f20;
                union { u32 u; f32 f; } c_pi, c_a, c_b;
                c_pi.u = 0x40490fdbu;
                c_a.u  = 0x40f428f6u;
                c_b.u  = 0x41c50a3du;
                *(f32 *)(s0 + 0x730) += (c_pi.f * dt) * (c_a.f + c_b.f * abs_rpm);
                math_euler_to_matrix(0.0f, 0.0f, *(f32 *)(s0 + 0x730), mat);
                *(u128 *)(mat + 12) = *(u128 *)(s0 + 0x710);
                ps2_vmul_mat4x4((f32 *)(s0 + 0x5e0), (const f32 *)(*(u8 **)(s1 + 0x0c) + 0xa0), mat);
            } else {
                f32 f2 = 2.0f * f20;
                f32 v[4];
                const f32 *car_mat;
                if (f2 > 1.0f) f2 = 1.0f;
                v[0] = *(f32 *)(s0 + 0x710);
                v[1] = *(f32 *)(s0 + 0x714);
                v[2] = *(f32 *)(s0 + 0x718) - 0.125f * f2;
                v[3] = 1.0f;
                car_mat = (const f32 *)(*(u8 **)(s1 + 0x0c) + 0xa0);
                mat4_mul_v4((f32 *)(s0 + 0x610), car_mat, v);
                ((u128 *)(s0 + 0x5e0))[0] = ((const u128 *)car_mat)[0];
                ((u128 *)(s0 + 0x5e0))[1] = ((const u128 *)car_mat)[1];
                ((u128 *)(s0 + 0x5e0))[2] = ((const u128 *)car_mat)[2];
            }
        }
    }

    if (*(s32 *)(s0 + 0x6e0) != 0) {
        f32 v[4];
        const f32 *car_mat;
        v[0] = *(f32 *)(s0 + 0x720);
        v[1] = *(f32 *)(s0 + 0x724);
        v[2] = *(f32 *)(s0 + 0x728) + 0.125f * f20;
        v[3] = 1.0f;
        car_mat = (const f32 *)(*(u8 **)(s1 + 0x0c) + 0xa0);
        mat4_mul_v4((f32 *)(s0 + 0x6a0), car_mat, v);
        ((u128 *)(s0 + 0x670))[0] = ((const u128 *)car_mat)[0];
        ((u128 *)(s0 + 0x670))[1] = ((const u128 *)car_mat)[1];
        ((u128 *)(s0 + 0x670))[2] = ((const u128 *)car_mat)[2];
    }
}
