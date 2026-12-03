/* @orig func_001BD7D0 0x001BD7D0 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern s32 actor_base_dispatch(u32 cmd, void *obj, void *arg3, s32 flag); /* func_0016D0A0 */
extern s32  math_rand_next_b(void); /* func_00127E70 */
extern void *phys_prop_get_preset_for_obj(void *a0); /* func_0014AF60 */
extern f32  track_query_ground(void *a0, void *a1, void *a2); /* func_00162670 */
/* EABI: $a0, $f12, $f13, $f14 (callee is naked asm; its def should be typed IFFF) */
extern void math_euler_to_matrix(f32 rx, f32 ry, f32 rz, void *out); /* func_00121780 */

/*
 * func_001BD7D0
 *
 * Initializes and transforms object state from vehicle/track configuration.
 * Reads angular/transform properties, computes orientation/heading angles,
 * sets up positional offsets and calls vector math routines via COP2/VU0.
 */
void actor_prop_init(u8 *obj, u8 **context, void *unused)
{
    u8 *ctx_4;
    u8 *cfg;
    void *item_ptr;
    s32 angle_idx;
    f32 angle_rad;
    s16 clamp_val;
    void *res_14af60;

    actor_base_dispatch(2, obj, context, (s32)unused);

    ctx_4 = context[1];
    cfg = context[2];

    if (ctx_4 == NULL) {
        *(u32 *)(obj + 0xEC) = 0;
    } else {
        item_ptr = *(void **)(ctx_4 + 0x10);
        if (item_ptr == NULL) {
            *(u32 *)(obj + 0xEC) = 0;
        } else {
            *(u32 *)(obj + 0xEC) = *(u32 *)item_ptr;
        }
    }

    angle_idx = *(s16 *)(cfg + 0x26);
    if (angle_idx < 0) {
        angle_idx = math_rand_next_b() & 0xFFF;
    }

    /* 0x3ac90fdb corresponds to (2 * PI / 4096.0f) ~= 0.0015339808f */
    angle_rad = (f32)angle_idx * 0.0015339808f;

    *(u32 *)(obj + 0xF0) = *(u16 *)(cfg + 0x24);
    *(u32 *)(obj + 0xF8) = 0;
    *(s32 *)(obj + 0xFC) = (s32)*(s8 *)(cfg + 0x28);
    *(s32 *)(obj + 0x100) = (s32)*(s8 *)(cfg + 0x29);

    clamp_val = *(s16 *)(cfg + 0x2A);
    if (clamp_val < 0) {
        clamp_val = 0;
    }
    *(s16 *)(obj + 0x104) = clamp_val;

    clamp_val = *(s16 *)(cfg + 0x2C);
    if (clamp_val < 0) {
        clamp_val = 0;
    }
    *(s16 *)(obj + 0x106) = clamp_val;

    clamp_val = *(s16 *)(cfg + 0x2E);
    if (clamp_val < 0) {
        clamp_val = 0;
    }
    *(s16 *)(obj + 0x108) = clamp_val;

    res_14af60 = phys_prop_get_preset_for_obj(obj);
    if (res_14af60 != NULL && (*(u32 *)res_14af60 & 0x10) != 0) {
        *(u32 *)(obj + 0xF0) |= 0x38;
    }

    math_euler_to_matrix(angle_rad, 0.0f, 0.0f, obj + 0x10);

    if ((*(u16 *)(cfg + 0x24) & 1) == 0 || *(u8 **)(obj + 0x80) == NULL) {
        math_euler_to_matrix(angle_rad, 0.0f, 0.0f, obj + 0x10);
    } else {
        f32 res_162670;
        u8 *target_obj;

        res_162670 = track_query_ground(obj + 0xB4, obj + 0x40, obj + 0x20);

        if (*(u32 *)(obj + 0xB4) != 0) {
            /* VU0 vector operations: cross product, normalization, transform */
            {
                f32 *v1 = (f32 *)(obj + 0x10);
                f32 *v2 = (f32 *)(obj + 0x20);
                f32 *v3 = (f32 *)(obj + 0x30);
                v3[0] = v1[1] * v2[2] - v1[2] * v2[1];
                v3[1] = v1[2] * v2[0] - v1[0] * v2[2];
                v3[2] = v1[0] * v2[1] - v1[1] * v2[0];
                f32 len2 = v3[0] * v3[0] + v3[1] * v3[1] + v3[2] * v3[2];
                f32 inv = (len2 > 0.0f) ? (1.0f / sqrtf(len2)) : 0.0f;
                v3[0] *= inv;
                v3[1] *= inv;
                v3[2] *= inv;
                v1[0] = v2[1] * v3[2] - v2[2] * v3[1];
                v1[1] = v2[2] * v3[0] - v2[0] * v3[2];
                v1[2] = v2[0] * v3[1] - v2[1] * v3[0];
            }

            *(f32 *)(obj + 0x44) = res_162670;

            target_obj = *(u8 **)(obj + 0x80);

            {
                f32 f0 = *(f32 *)(target_obj + 0x44);
                f32 *v20 = (f32 *)(obj + 0x20);
                f32 *v40 = (f32 *)(obj + 0x40);
                v40[0] += v20[0] * f0;
                v40[1] += v20[1] * f0;
                v40[2] += v20[2] * f0;
            }

            /* Invert vector components and transform matrix */
            {
                f32 neg_in[4] __attribute__((aligned(16)));
                f32 out4[4] __attribute__((aligned(16)));
                neg_in[0] = -*(f32 *)(target_obj + 0x30);
                neg_in[1] = -*(f32 *)(target_obj + 0x34);
                neg_in[2] = -*(f32 *)(target_obj + 0x38);
                neg_in[3] = *(f32 *)(target_obj + 0x3C);
                ps2_vmul_mat4x4_v4(out4, (const f32 *)(obj + 0x10), neg_in);
                *(f32 *)(obj + 0x40) = out4[0];
                *(f32 *)(obj + 0x44) = out4[1];
                *(f32 *)(obj + 0x48) = out4[2];
                *(f32 *)(obj + 0x4C) = out4[3];
            }
        }
    }

    *(u32 *)(obj + 0xF4) = 0;
    *(u32 *)(obj + 0x10C) = 0;
    *(u32 *)(obj + 0x110) = 0;
}
