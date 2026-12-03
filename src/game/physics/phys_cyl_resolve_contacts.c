/* @orig func_0014D410 0x0014D410 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern void phys_cyl_test_walls(void *obj, void *origin); /* func_0014D130 */
extern void phys_cyl_test_ground(void *obj, void *arg1, void *arg2, void *arg3); /* func_0014D0A0 */
extern void phys_apply_contact_impulse(f32 arg0, f32 arg1, f32 arg2, f32 arg3, void *arg4, void *arg5, s32 arg6, void *sp_60, void *sp_70, void *sp_50); /* func_0014C870 */
extern void phys_body_add_force_scaled_torque(f32 arg0, void *arg1, void *sp_60, void *sp_50); /* func_00148510 */

/*
 * func_0014D410
 *
 * Processes suspension / wheel physics & shock calculations for two wheel positions
 * (front and rear). Checks flag bits at offset 0x1A0 (bits 1 and 0), computes shock
 * damping / forces using parameters from sub-structures, and updates motion vectors.
 */
void phys_cyl_resolve_contacts(f32 arg0, void *arg1, void *arg2, void *arg3)
{
    /* Register mapping based on disassembly:
     * $f20 : arg0 (passed in $f12, saved to stack/f20)
     * $s0  : arg3
     * $s1  : arg2
     * $a1 in caller: arg2 passed initially in $a1?
     * Let's trace args:
     * 0014D424: swc1 $f20, ($sp)
     * 0014D428: lw $v1, 0x1a0($a1)
     * 0014D42C: sd $s0, 0x10($sp)
     * 0014D430: mov.s $f20, $f12
     * 0014D434: andi $v1, $v1, 2
     * 0014D43C: sd $s1, 0x20($sp)
     * 0014D440: addiu $a1, $s0, 0x100
     * 0014D444: addiu $s2, $s1, 0x80
     * 0014D44C: sd $s2, 0x30($sp)
     * Here $a1 was moved to $s1, $a2 was moved to $s0!
     * Specifically:
     * 0014D42C: 70c08628 -> sq/sd: move $s0, $a2
     * 0014D43C: 70a08e28 -> move $s1, $a1
     */

    u8 *car = (u8 *)arg2;
    u8 *ctx = (u8 *)arg3;
    u32 flags;
    f32 factor;
    f32 fZero = 0.0f;
    f32 forceParam;
    u8 stack_buf50[16] __attribute__((aligned(16)));
    u8 stack_buf60[16] __attribute__((aligned(16)));
    u8 stack_buf70[16] __attribute__((aligned(16)));
    u8 stack_buf80[16] __attribute__((aligned(16)));
    u8 stack_buf90[16] __attribute__((aligned(16)));
    u8 stack_bufA0[16] __attribute__((aligned(16)));
    volatile u8 frame_pad[0x20];   /* GCC frame 0x90 -> 0xB0 like the original */

    /* Note: $a0 is unused, f12 has float arg0 */
    /* $a1 is arg1 (which is car), $a2 is arg2 (which is ctx) */
    /* EABI: f12 = arg0, a0 = arg1 (unused), a1 = arg2 = car ($s1), a2 = arg3 = ctx ($s0). The old n32
     * 'positional' numbering (float in slot 0) had shifted these by one. */
    car = (u8 *)arg2;
    frame_pad[0] = 0;
    ctx = (u8 *)arg3;

    flags = *(u32 *)(car + 0x1a0);
    if (flags & 2) {
        u8 *subObj = car + 0x80;
        phys_cyl_test_walls(car, ctx + 0x100);

        if (*(s16 *)(subObj + 0x20) != 0) {
            *(u32 *)(car + 0x70) = 0;

            factor = *(f32 *)(ctx + 0x164) * 2.0115292f;

            forceParam = 0.0f;
            if (*(f32 *)(car + 0x1e0) == fZero) {
                forceParam = *(f32 *)(car + 0x1c0);
            }

            phys_apply_contact_impulse(arg0, *(f32 *)(car + 0x1b8), factor * *(f32 *)(car + 0x1bc), forceParam, subObj, ctx, 1, stack_buf60, stack_buf70, stack_buf50);
            phys_body_add_force_scaled_torque(*(f32 *)(car + 0x1c4), ctx, stack_buf50, stack_buf60);   /* a1 = sp+0x50, a2 = sp+0x60 */
        }
    }

    if (*(u32 *)(car + 0x1a0) & 1) {
        u8 *subObj2 = car + 0xd0;
        phys_cyl_test_ground(car, ctx + 0x100, subObj2, subObj2);

        if (*(s16 *)(subObj2 + 0x20) != 0) {
            f32 damping;

            *(u32 *)(car + 0x70) = 0;
            *(u32 *)(car + 0x74) = 0;

            factor = *(f32 *)(ctx + 0x164) * 2.0115292f;

            forceParam = 0.0f;
            if (*(f32 *)(car + 0x1e0) == fZero) {
                forceParam = *(f32 *)(car + 0x1d0);
            }

            phys_apply_contact_impulse(arg0, *(f32 *)(car + 0x1c8), factor * *(f32 *)(car + 0x1cc), forceParam, subObj2, ctx, 1, stack_buf90, stack_bufA0, stack_buf80);

            if (*(u32 *)(car + 0x1a0) & 0x04000000) {
                damping = *(f32 *)(car + 0x1d4) * 0.5f;
            } else {
                damping = *(f32 *)(car + 0x1d4);
            }

            phys_body_add_force_scaled_torque(damping, ctx, stack_buf80, stack_buf90);   /* a1 = sp+0x80, a2 = sp+0x90 */
        }
    }
}
