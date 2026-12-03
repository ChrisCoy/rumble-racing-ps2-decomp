/* @orig func_00144B30 0x00144B30 */
#include "ps2types.h"

/*
 * func_00144B30:
 * Calculates spatial/camera/transformation parameters, evaluates trigonometric
 * lookup tables (sine/cosine at D_00000954 / gp-relative table) based on angles
 * in arg1, and stores generated data and matrix/vector components into arg2.
 */

extern void fx_emitter_desc_init_tire(void *obj, void *src, s32 arg2, s32 arg3, s32 arg4, f32 f12, f32 f13);
extern void fx_emitter_desc_init_trail(void *obj, const f32 *params, u32 a2, u32 a3, u32 t0, f32 f12, f32 f13);
extern u32 fx_obj_spawn(u32 *in);
extern void phys_get_box_corner(u32 a0, u32 a1, u32 *out);

/* sine table pointer lives at gp+0x954 */
#define SIN_TABLE ((f32 *)GP32(0x954))

void car_fx_spawn_attach_pair(u32 *arg0, f32 *arg1, u32 *arg2) {
    u32 stack_40[0x44] __attribute__((aligned(16)));               /* sp+0x40 .. sp+0xF0, one contiguous record */
    u32 *stack_a0 = &stack_40[24];    /* sp+0xA0 */
    f32 sin_val;
    f32 cos_val;
    u32 idx;
    f32 angle_y;
    f32 angle_x;
    for (s32 zi = 0; zi < 0x44; zi++) stack_40[zi] = 0;

    /* Original prolog saves s0-s2, ra via sd/sq instructions */
    /* Calls func_0012FC90 */
    /* a0 = stack_40, a1 = arg0[0x9d0/4], a2 = *(u32*)arg0[5], a3 = arg0[3] + 0x60, t0 = arg0[3] + 0x80 */
    /* f12 = arg1[1], f13 = arg1[2] */
    {
        u32 v0_3 = arg0[3];
        u32 v1_5 = arg0[5];
        u32 *v1_ptr = *(u32 **)v1_5;
        fx_emitter_desc_init_tire(stack_40, (void *)arg0[0x9d0 / 4], (s32)v1_ptr, v0_3 + 0x60, v0_3 + 0x80, arg1[1], arg1[2]);
    }

    stack_40[31] = *(u32 *)(arg0[4] + 0xc); /* sp + 0xbc */

    phys_get_box_corner(*(u32 *)arg0[5], *(u32 *)arg1, stack_a0);

    *(f32 *)((u8 *)stack_40 + 0xa0) = *(f32 *)arg0[0x9d0 / 4] * 4.0f; /* sp + 0xe0 */
    arg2[0] = fx_obj_spawn(stack_40);

    {
        u32 *v0_ptr = *(u32 **)arg0[5];
        fx_emitter_desc_init_trail(stack_40, (const f32 *)arg0[0x9d0 / 4], (u32)v0_ptr, 0, 0, arg1[1], arg1[2]);
    }

    stack_40[31] = *(u32 *)(arg0[4] + 0xc);
    arg2[1] = fx_obj_spawn(stack_40);
    arg2[2] = 0;

    angle_y = arg1[2];
    if (angle_y == 0.0f) {
        *((f32 *)&arg2[9]) = 1.0f;
        arg2[10] = 0;
        arg2[8] = 0;
    } else {
        /* 0x4522f983 is approximately 2607.5945f (16384 / (2*pi)) */
        idx = (u32)(angle_y * 2607.5945f);
        sin_val = SIN_TABLE[idx & 0x3fff];
        cos_val = SIN_TABLE[(idx + 0x1000) & 0x3fff];

        angle_x = arg1[1];
        if (angle_x == 0.0f) {
            arg2[8] = 0;
            *((f32 *)&arg2[9]) = cos_val;
            *((f32 *)&arg2[10]) = sin_val;
        } else {
            f32 sin_x;
            f32 cos_x;
            idx = (u32)(angle_x * 2607.5945f);
            sin_x = SIN_TABLE[idx & 0x3fff];
            cos_x = SIN_TABLE[(idx + 0x1000) & 0x3fff];

            *((f32 *)&arg2[9]) = cos_val;
            *((f32 *)&arg2[8]) = sin_val * sin_x;
            *((f32 *)&arg2[10]) = sin_val * cos_x;
        }
    }

    arg2[11] = 0;

    /* 128-bit copy from stack_a0 to arg2[4..7] */
    arg2[4] = stack_a0[0];
    arg2[5] = stack_a0[1];
    arg2[6] = stack_a0[2];
    arg2[7] = stack_a0[3];

    arg2[3] = *(u32 *)arg1;
}
