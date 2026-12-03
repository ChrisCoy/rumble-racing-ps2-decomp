/* @orig func_0014F6E0 0x0014F6E0 */
#include "ps2types.h"

/* Forward declarations of unknown callees */
extern void phys_box_test_walls(void *a0, void *a1); /* naked callee reads $a0/$a1 directly */
extern void phys_apply_contact_impulse(f32 unused_f12, f32 impulseScale, f32 maxImpulse, f32 friction,
                          f32 *contact, u8 *body, s32 isRelative, f32 *rel,
                          f32 *outPoint, f32 *outImpulse);
extern void phys_body_add_force_axis_torque(f32 f12, void *a1, void *a2, void *a3, u32 t0);
extern void phys_body_add_force_scaled_torque(f32 f12, void *a1, void *a2, void *a3);
extern void phys_box_average_ground_contacts(void *data);

/*
 * func_0014F6E0
 *
 * Vehicle / wheel physics collision and response handler.
 * Evaluates wheel contact flags, computes ground interaction via func_0014C870,
 * adjusts impulse vectors with VU0 / COP2 / vector math when needed,
 * and passes the calculated forces to func_00148510 / func_00148570.
 */
void phys_box_resolve_contacts(f32 f12, void *param_2, u8 *param_3, u8 *param_4)
{
    f32 stack_vec1[4] __attribute__((aligned(16))); /* sp+0x50 */
    f32 stack_vec2[4] __attribute__((aligned(16))); /* sp+0x60 */
    f32 stack_vec3[4] __attribute__((aligned(16))); /* sp+0x70 */
    f32 stack_vec4[4] __attribute__((aligned(16))); /* sp+0x80 */
    f32 stack_vec5[4] __attribute__((aligned(16))); /* sp+0x90 */
    f32 stack_vec6[4] __attribute__((aligned(16))); /* sp+0xa0 */
    f32 stack_vec7[4] __attribute__((aligned(16))); /* sp+0xb0 */
    f32 stack_vec8[4] __attribute__((aligned(16))); /* sp+0xc0 */
    f32 f21;

    f21 = f12;
    *(u64 *)(param_3 + 0x3d0) = 0;

    if (*(u32 *)(param_3 + 0x1a0) & 2) {
        phys_box_test_walls(param_3, param_4);
        if (*(s16 *)(param_3 + 0xa0) != 0) {
            f32 f15 = 0.0f;
            *(u32 *)(param_3 + 0x70) = 0;

            if (*(f32 *)(param_3 + 0x1e0) == 0.0f) {
                f15 = *(f32 *)(param_3 + 0x1c0);
            }

            {
                f32 f14 = (*(f32 *)(param_4 + 0x164) * 2.0115292f) * *(f32 *)(param_3 + 0x1bc);
                phys_apply_contact_impulse(f21, *(f32 *)(param_3 + 0x1b8), f14, f15,
                              (f32 *)(param_3 + 0x80), param_4, 0,
                              stack_vec2, stack_vec3, stack_vec1);
            }

            if ((*(u32 *)(param_3 + 0xac) & 1) == 0) {
                if (*(u32 *)(param_3 + 0x1a0) & 8) {
                    f32 dot = *(f32 *)(param_3 + 0x120) * *(f32 *)(param_3 + 0x90)
                            + *(f32 *)(param_3 + 0x124) * *(f32 *)(param_3 + 0x94)
                            + *(f32 *)(param_3 + 0x128) * *(f32 *)(param_3 + 0x98);

                    if (dot > 0.001953f) {
                        {
                            f32 *v120 = (f32 *)(param_3 + 0x120);
                            f32 *v90 = (f32 *)(param_3 + 0x90);
                            f32 *v4 = (f32 *)stack_vec4;
                            f32 *v1 = (f32 *)stack_vec1;
                            f32 len2 = 0.0f;
                            for (int k = 0; k < 4; k++) {
                                v4[k] = v90[k] - v120[k] * dot;
                                len2 += v4[k] * v4[k];
                            }
                            /* vrsqrt Q, vf0.w, vf10.x: round toward zero, +max for a zero length */
                            f32 inv_len = ps2_rsqrtf_rz(len2);
                            for (int k = 0; k < 4; k++) {
                                v4[k] *= inv_len;
                            }
                            f32 proj = v1[0] * v4[0] + v1[1] * v4[1] + v1[2] * v4[2];
                            for (int k = 0; k < 4; k++) {
                                v1[k] = v4[k] * proj;
                            }
                        }
                    }
                }

                if (*(u32 *)(param_3 + 0x1a0) & 0x10) {
                    phys_body_add_force_axis_torque(*(f32 *)(param_3 + 0x1c4), param_4, stack_vec1, stack_vec2, 1);
                    goto check_secondary;
                }
                phys_body_add_force_scaled_torque(*(f32 *)(param_3 + 0x1c4), param_4, stack_vec1, stack_vec2);
            } else {
                phys_body_add_force_scaled_torque(*(f32 *)(param_3 + 0x1c4), param_4, stack_vec1, stack_vec2);
            }
        }
    }

check_secondary:
    if (*(u32 *)(param_3 + 0x1a0) & 1) {
        u8 *sub_comp = param_3 + 0xd0;
        phys_box_average_ground_contacts(param_3);

        if (*(s16 *)(sub_comp + 0x20) != 0) {
            if (param_2 == NULL || (*(u32 *)((u8 *)param_2 + 0x1c) & 0x100000) == 0) {
                f32 f15 = 0.0f;
                if (*(f32 *)(param_3 + 0x1e0) == 0.0f) {
                    f15 = *(f32 *)(param_3 + 0x1d0);
                }

                {
                    f32 f14 = *(f32 *)(param_4 + 0x160) * *(f32 *)(param_3 + 0x1cc);
                    phys_apply_contact_impulse(f21, *(f32 *)(param_3 + 0x1c8), f14, f15,
                                  (f32 *)sub_comp, param_4, 0,
                                  stack_vec6, stack_vec7, stack_vec5);
                }

                /*
                 * Original 0014F974..0014FA9C computes $f20 from inclination angles, then
                 * unconditionally clears $v0 (0014F994 / 0014FA94: paddub $v0, $zero, $zero)
                 * and executes 0014FA98: beqz $v0, 0x14fcac, skipping the disabled rebound
                 * block (0014FAA0..0014FCA8) on every path.
                 */
                *(u32 *)(param_3 + 0x70) = 0;
                *(u32 *)(param_3 + 0x74) = 0;
                phys_body_add_force_scaled_torque(1.0f, param_4, stack_vec5, stack_vec6);
            }
        }
    }
}
