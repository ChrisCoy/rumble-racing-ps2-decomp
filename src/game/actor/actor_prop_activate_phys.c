/* @orig func_0014BB50 0x0014BB50 */
#include "ps2types.h"

/* Forward declarations */
void actor_prop_activate_phys(u8 *param_1);
extern u8 *phys_prop_get_preset_for_obj(void *obj); /* func_0014AF60 */
extern u8 *phys_obj_create(void *param_1); /* func_0014A630 */
extern void actor_prop_apply_launch_impulse(u8 *param_1); /* func_0014BD20 */

/*
 * func_0014BB50
 *
 * Initializes an audio or vehicle subsystem component based on configuration
 * structures and registers it with the entity.
 */
void actor_prop_activate_phys(u8 *param_1)
{
    u8 *config;
    u8 *created_obj;
    /* 0x80 (not 0x60): keeps the frame at the original 0xA0 so callee 0014A630 sees the same stale stack below it */
    u8 stack_buf[0x80] __attribute__((aligned(8)));   /* GCC: aligned(16) forces a realigned 0xB0 frame; at sp+0 it is 16-aligned anyway (frames are rounded to 16) */

    config = phys_prop_get_preset_for_obj(param_1);
    if (config == NULL) {
        return;
    }

    *(u8 **)&stack_buf[0x00] = param_1 + 0x10;
    *(u32 *)&stack_buf[0x04] = *(u32 *)(param_1 + 0x80);
    *(u8 **)&stack_buf[0x08] = param_1 + 0xb4;

    /* Copy 16 bytes (4 words) from param_1 + 0x40 to stack_buf + 0x10 */
    *(u32 *)&stack_buf[0x10] = *(u32 *)(param_1 + 0x40);
    *(u32 *)&stack_buf[0x14] = *(u32 *)(param_1 + 0x44);
    *(u32 *)&stack_buf[0x18] = *(u32 *)(param_1 + 0x48);
    *(u32 *)&stack_buf[0x1c] = *(u32 *)(param_1 + 0x4c);

    if (*(s32 *)(param_1 + 0x100) < 0) {
        stack_buf[0x20] = *(u8 *)(config + 4);
    } else {
        stack_buf[0x20] = *(u8 *)(param_1 + 0x100);
    }

    *(f32 *)&stack_buf[0x30] = 1.0f;
    *(f32 *)&stack_buf[0x34] = 1.0f;
    *(f32 *)&stack_buf[0x38] = 1.0f;
    *(f32 *)&stack_buf[0x3c] = 1.0f;

    *(f32 *)&stack_buf[0x44] = *(f32 *)(config + 8);
    *(f32 *)&stack_buf[0x48] = *(f32 *)(config + 0xc);
    *(f32 *)&stack_buf[0x4c] = *(f32 *)(config + 0x10);
    *(f32 *)&stack_buf[0x50] = *(f32 *)(param_1 + 0xf4);

    /* Floating point calculation:
     * f4 = 4.44800043f (0x408e5604)
     * f2 = 209.970001f (0x4351f852)
     * f1 = 0.0009765625f (0x3a800000 = 1/1024)
     * f0 = 2.01152921f (0x4000bce5)
     */
    {
        f32 in_val = *(f32 *)(config + 0x18);
        f32 mul1 = 4.448f * in_val;
        f32 mul2 = 209.970001f * mul1;
        f32 mul3 = 0.0009765625f * mul2;
        *(f32 *)&stack_buf[0x40] = mul3 / 2.01152921f;
    }

    *(u32 *)&stack_buf[0x54] = 0;
    *(u32 *)&stack_buf[0x58] = 0;

    if (*(u32 *)config & 8) {
        *(u32 *)&stack_buf[0x54] |= 2;
    }

    created_obj = phys_obj_create(&stack_buf[0x00]);
    if (created_obj == NULL) {
        return;
    }

    *(u8 **)(param_1 + 0xa8) = created_obj;
    *(u8 **)(created_obj + 0x40) = param_1;

    {
        u8 *owner = *(u8 **)(created_obj + 0x40);
        u32 flags = *(u32 *)(owner + 0xd4);
        if (flags & 8) {
            *(u32 *)(created_obj + 0x38) |= 0x80000000;
        } else {
            *(u32 *)(owner + 0xd4) = flags | 8;
        }
    }

    if (*(u32 *)config & 0x40) {
        u8 *sub_obj = *(u8 **)(created_obj + 0x0c);
        *(u32 *)(sub_obj + 0x144) |= 1;
    } else {
        actor_prop_apply_launch_impulse(created_obj);
    }

    if (*(u32 *)(param_1 + 0xf0) & 0x40) {
        u8 *sub_obj2 = *(u8 **)(created_obj + 0x10);
        *(u32 *)(sub_obj2 + 0x1a0) |= 0x20;
    }

    {
        u8 *owner2 = *(u8 **)(created_obj + 0x40);
        *(u32 *)(owner2 + 0x88) |= 0x20;
    }
}
