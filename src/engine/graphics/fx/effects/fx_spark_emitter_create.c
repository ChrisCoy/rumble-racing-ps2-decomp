/* @orig func_00173090 0x00173090 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern void *heap_alloc(u32 size, s32 arg1, s32 arg2);
extern void heap_free(void *ptr);
extern s32 math_rand_next_a(void);
extern void math_euler_to_matrix(f32 pitch, f32 yaw, f32 roll, void *out_matrix);
extern s32 freelist_pool_init(void *ptr, s32 arg1, s32 arg2);
extern void fx_particle_compute_stage_rates(void *obj, void *vec);

/*
 * func_00173090:
 * Allocates and initializes an object (size 0xb0) using parameters from input struct.
 */
void *fx_spark_emitter_create(u8 *param_1)
{
    u8 *obj;
    f32 f20_pitch;
    f32 f1_yaw;
    u8 matrix_buf[0x40];
    f32 extents[3];
    u32 flags;

    obj = (u8 *)heap_alloc(0xb0, 2, 0x40);
    if (obj == NULL) {
        return NULL;
    }

    if ((u8)freelist_pool_init(obj + 4, 0x50, 0x64) != 1) {
        heap_free(obj);
        return NULL;
    }

    *(u32 *)(obj + 0xa0) = *(u32 *)(param_1 + 0x68);

    /* 128-bit copy from param_1 + 0x00 to obj + 0x90 (instructions: 7a280000, 7c680000...) */
    *(u64 *)(obj + 0x90) = *(u64 *)(param_1 + 0x00);
    *(u64 *)(obj + 0x98) = *(u64 *)(param_1 + 0x08);

    *(f32 *)(obj + 0x10) = *(f32 *)(param_1 + 0x10);
    *(f32 *)(obj + 0x14) = *(f32 *)(param_1 + 0x14);
    *(f32 *)(obj + 0x6c) = *(f32 *)(param_1 + 0x48);
    *(f32 *)(obj + 0x70) = *(f32 *)(param_1 + 0x58);
    *(f32 *)(obj + 0x74) = *(f32 *)(param_1 + 0x5c);
    *(f32 *)(obj + 0x78) = *(f32 *)(param_1 + 0x60);
    *(u32 *)(obj + 0x64) = 0x3f000000;

    f20_pitch = *(f32 *)(param_1 + 0x4c);
    if (f20_pitch < 0.0f) {
        u32 rnd = (u32)math_rand_next_a();
        union {
            u32 u;
            f32 f;
        } conv;
        conv.u = ((rnd << 9) >> 9) | 0x3f800000;
        f20_pitch = -*(f32 *)(param_1 + 0x4c) * (conv.f - 1.0f);
    }

    f1_yaw = *(f32 *)(param_1 + 0x50);
    if (f1_yaw < 0.0f) {
        u32 rnd = (u32)math_rand_next_a();
        union {
            u32 u;
            f32 f;
        } conv;
        conv.u = ((rnd << 9) >> 9) | 0x3f800000;
        f1_yaw = -*(f32 *)(param_1 + 0x50) * (conv.f - 1.0f);
    }

    math_euler_to_matrix(f20_pitch, -f1_yaw, 0.0f, &matrix_buf[0]);

    *(f32 *)(obj + 0x80) = *(f32 *)&matrix_buf[0x20] * *(f32 *)(param_1 + 0x54);
    *(f32 *)(obj + 0x84) = *(f32 *)&matrix_buf[0x24] * *(f32 *)(param_1 + 0x54);
    *(f32 *)(obj + 0x88) = *(f32 *)&matrix_buf[0x28] * *(f32 *)(param_1 + 0x54);

    *(f32 *)(obj + 0x1c) = *(f32 *)(param_1 + 0x18);
    *(f32 *)(obj + 0x28) = *(f32 *)(param_1 + 0x1c);
    *(f32 *)(obj + 0x34) = *(f32 *)(param_1 + 0x20);
    *(f32 *)(obj + 0x20) = *(f32 *)(param_1 + 0x24);
    *(f32 *)(obj + 0x2c) = *(f32 *)(param_1 + 0x28);
    *(f32 *)(obj + 0x38) = *(f32 *)(param_1 + 0x2c);
    *(f32 *)(obj + 0x24) = *(f32 *)(param_1 + 0x30);
    *(f32 *)(obj + 0x30) = *(f32 *)(param_1 + 0x34);
    *(f32 *)(obj + 0x3c) = *(f32 *)(param_1 + 0x38);

    extents[0] = *(f32 *)(param_1 + 0x3c);
    extents[1] = *(f32 *)(param_1 + 0x40);
    extents[2] = *(f32 *)(param_1 + 0x44);

    fx_particle_compute_stage_rates(obj, extents);

    flags = 0;
    if (*(f32 *)(param_1 + 0x54) != 0.0f || *(f32 *)(param_1 + 0x58) != 0.0f || *(f32 *)(param_1 + 0x5c) != 0.0f) {
        flags = 0x80000000;
    }

    *(u32 *)(obj + 0x68) = *(u32 *)(param_1 + 0x64) | flags;

    if (*(f32 *)(param_1 + 0x48) < *(f32 *)(param_1 + 0x54) * (extents[0] + extents[1] + extents[2])) {
        *(u32 *)(obj + 0x68) |= 0x40000000;
    }

    *(u32 *)obj = 0;
    return obj;
}
