/* @orig func_0014DBD0 0x0014DBD0 */
#include "ps2types.h"

/*
 * func_0014DBD0 - Updates wheel/suspension physics & audio/effects for front/rear sets
 * SLUS_201.74 @ 0x0014DBD0
 */

extern void phys_box_test_walls(void *a0, void *a1); /* func_0014F3A0 */
extern void phys_sphere_test_ground(void *a0, void *a1, f32 f12); /* func_0014D860 */
extern void phys_apply_contact_impulse(f32 f12, f32 f13, f32 f14, f32 f15, void *a0, void *a1, s32 a2, void *a3, void *t0, void *t1); /* func_0014C870 */
extern void phys_body_add_force_scaled_torque(f32 f12, void *a0, void *a1, void *a2); /* func_00148510 */

/* NOTE: $a0 is part of the (function-pointer) calling convention but unused;
 * the original reads its real arguments from $a1 and $a2. */
void phys_sphere_resolve_contacts(f32 f12, void *unused_a0, void *a1, void *a2) {
    (void)unused_a0;
    u8 *s1 = (u8 *)a1;
    u8 *s0 = (u8 *)a2;
    f32 arg_f12 = f12;
    u8 stack_buf[0xb0] __attribute__((aligned(16)));

    if (*(u32 *)(s1 + 0x1a0) & 2) {
        u8 *s2 = s1 + 0x80;
        phys_box_test_walls(s1, s0);  /* original: $a0 = $s1 (not s1+0x80) */
        if (*(s16 *)(s2 + 0x20) != 0) {
            f32 zero_float = 0.0f;
            f32 f15 = 0.0f;
            *(u32 *)(s1 + 0x70) = 0;
            if (*(f32 *)(s1 + 0x1e0) == zero_float) {
                f15 = *(f32 *)(s1 + 0x1c0);
            }
            {
                f32 scale = 2.0115292f;
                f32 f14 = (*(f32 *)(s0 + 0x164) * scale) * *(f32 *)(s1 + 0x1bc);
                f32 f13 = *(f32 *)(s1 + 0x1b8);
                phys_apply_contact_impulse(arg_f12, f13, f14, f15, s2, s0, 1, &stack_buf[0x60], &stack_buf[0x70], &stack_buf[0x50]);
            }
            phys_body_add_force_scaled_torque(*(f32 *)(s1 + 0x1c4), s0, &stack_buf[0x50], &stack_buf[0x60]);
        }
    }

    if (*(u32 *)(s1 + 0x1a0) & 1) {
        u8 *s2 = s1 + 0xd0;
        phys_sphere_test_ground(s1, s0, arg_f12);   /* $a0 = $s1 (not s1+0xd0) */
        if (*(s16 *)(s2 + 0x20) != 0) {
            f32 zero_float = 0.0f;
            f32 f15 = 0.0f;
            *(u32 *)(s1 + 0x70) = 0;
            *(u32 *)(s1 + 0x74) = 0;
            {
                f32 scale = 2.0115292f;
                f32 f2 = *(f32 *)(s0 + 0x164) * scale;
                if (*(f32 *)(s1 + 0x1e0) == zero_float) {
                    f15 = *(f32 *)(s1 + 0xd0 + 0x100); /* 0x1d0 */
                }
                {
                    f32 f14 = f2 * *(f32 *)(s1 + 0x1cc);
                    f32 f13 = *(f32 *)(s1 + 0x1c8);
                    phys_apply_contact_impulse(arg_f12, f13, f14, f15, s2, s0, 1, &stack_buf[0x90], &stack_buf[0xa0], &stack_buf[0x80]);
                }
            }
            {
                f32 next_f12;
                if (*(u32 *)(s1 + 0x1a0) & 0x04000000) {
                    next_f12 = *(f32 *)(s1 + 0x1d4) * 0.5f;
                } else {
                    next_f12 = *(f32 *)(s1 + 0x1d4);
                }
                phys_body_add_force_scaled_torque(next_f12, s0, &stack_buf[0x80], &stack_buf[0x90]);
            }
        }
    }
}
