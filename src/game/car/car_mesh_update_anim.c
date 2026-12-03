/* @orig func_0013E7A0 0x0013E7A0 */
#include "ps2types.h"

extern void car_mesh_update_base(f32 dt, void *a0, void *a1); /* func_0013DD00 */
extern void math_euler_to_matrix(f32 rx, f32 ry, f32 rz, f32 *mat_out); /* func_00121780 */

void car_mesh_update_anim(f32 dt, void *a0, void *a1) {
    u8 *s1 = (u8 *)a0;
    u8 *s0 = (u8 *)a1;
    f32 rpm_ratio;
    f32 f14 = 0.0f;

    car_mesh_update_base(dt, s1, s0);

    {
        f32 max_rpm = *(f32 *)(*(u8 **)(s1 + 0x7c) + 4);
        f32 cur_rpm = *(f32 *)(s1 + 0x140);
        rpm_ratio = (cur_rpm > max_rpm) ? 1.0f : (cur_rpm / max_rpm);
    }

    if (*(s32 *)(s0 + 0x650) == 0) {
        return;
    }

    {
        u8 car_type = ((const u8 *)(ps2_gp + 0xa82))[((*(const u8 **)(s1 + 0xa08))[0x137]) * 8];
        const f32 *trig = (const f32 *)GP32(0x954);
        f32 gp_t = GPF32(-0x0700);
        union { u32 u; f32 f; } c1, c2, c_k, c_m;
        c1.u = 0x41c185a9u;
        c2.u = 0x418cbe4du;
        c_k.u = 0x4522f983u;
        c_m.u = 0x402a3d71u;

        if (car_type == 30) {
            f32 r = *(f32 *)(s1 + 0x140) / *(f32 *)(*(u8 **)(s1 + 0x7c) + 4);
            f32 phase = gp_t * (c1.f + c2.f * r);
            s32 i1 = (s32)(c_k.f * phase);
            s32 i2 = (s32)(c_k.f * (c_m.f * phase));
            f32 s = trig[i1 & 0x3fff];
            f32 c = trig[(i2 + 0x1000) & 0x3fff];
            s32 mode = *(s32 *)(*(u8 **)(s1 + 0x9d0) + 0x10);
            if (mode == 1) {
                union { u32 u; f32 f; } sc; sc.u = 0x3b930ffcu;
                f32 a = sc.f * (s * c);
                math_euler_to_matrix(0.0f, a, a, (f32 *)(s0 + 0x750));
            } else if (mode == 2) {
                union { u32 u; f32 f; } sc; sc.u = 0x3d69f686u;
                f32 a = sc.f * (s * c);
                math_euler_to_matrix(a, a, a, (f32 *)(s0 + 0x750));
            } else {
                math_euler_to_matrix(0.0f, 0.0f, 0.0f, (f32 *)(s0 + 0x750));
            }
        } else {
            f32 phase = gp_t * (c1.f + c2.f * rpm_ratio);
            s32 i1 = (s32)(c_k.f * phase);
            s32 i2 = (s32)(4096.0f + c_k.f * (c_m.f * phase));
            f32 s = trig[i1 & 0x3fff];
            f32 c = trig[i2 & 0x3fff];
            f32 abs_r = (rpm_ratio < 0.0f) ? -rpm_ratio : rpm_ratio;
            union { u32 u; f32 f; } c_amp, c_bias;
            f32 a;
            c_amp.u = 0x3d490fdbu;
            c_bias.u = 0x3e060a92u;
            a = (s * c) * (c_amp.f * (1.0f - abs_r));
            if (car_type == 34) {
                a *= 0.5f;
            }
            math_euler_to_matrix(0.0f, 0.0f, a + c_bias.f * f14, (f32 *)(s0 + 0x750));
        }
    }

    {
        f32 mat_s2[16] __attribute__((aligned(16)));
        ps2_vmul_mat4x4(mat_s2, (const f32 *)(*(u8 **)(s1 + 0x0c) + 0xa0), (const f32 *)(s0 + 0x750));
        {
            s32 i;
            for (i = 0; i < 4; i++) {
                ((u128 *)(s0 + 0x5e0))[i] = ((const u128 *)mat_s2)[i];
            }
        }

        if (*(s32 *)(s0 + 0x6e0) != 0) {
            f32 abs_r = (rpm_ratio < 0.0f) ? -rpm_ratio : rpm_ratio;
            union { u32 u; f32 f; } c_pi, c_a, c_b;
            f32 mat_p[16] __attribute__((aligned(16)));
            s32 i;
            c_pi.u = 0x40490fdbu;
            c_a.u  = 0x40f428f6u;
            c_b.u  = 0x416a147bu;
            *(f32 *)(s0 + 0x708) += (c_pi.f * dt) * (c_a.f + c_b.f * abs_r);
            math_euler_to_matrix(0.0f, 0.0f, *(f32 *)(s0 + 0x708), (f32 *)(s0 + 0x710));
            ps2_vmul_mat4x4(mat_p, mat_s2, (const f32 *)(s0 + 0x710));
            for (i = 0; i < 4; i++) {
                ((u128 *)(s0 + 0x670))[i] = ((const u128 *)mat_p)[i];
            }
        }
    }
}
