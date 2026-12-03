/* @orig func_001D5AD0 0x001D5AD0 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern void util_mem_copy(void *dst, void *src, s32 size); /* func_00120330 */
extern s32 hud_text_pool_spawn(u32 arg0, void *arg1); /* func_001D63E0 */
extern void hud_draw_element(f32 arg0, f32 arg1, f32 arg2, void *arg3, void *arg4); /* func_001D6F30 */

/*
 * Vector / 128-bit structure representing an aligned 16-byte value / color / vector.
 */
typedef struct Vector4 {
    f32 x, y, z, w;
} Vector4;

/*
 * Interpolation and update function for particle / track / object attributes.
 * Updates elapsed time, triggers initialization/callbacks via func_00120330 / func_001D63E0,
 * calculates interpolated positions / scales, and renders or spawns effects via func_001D6F30.
 */
s32 hud_sprite_step_tween(f32 dt, u8 *param2, u8 *param3, u8 *param4, u32 param5, s32 param6, f32 *out_x, f32 *out_y) {
    u8 stack_buf[0x90] __attribute__((aligned(16)));       /* sp + 0x90 */
    Vector4 v_eval __attribute__((aligned(16)));           /* sp + 0x120 */
    Vector4 shadow_color __attribute__((aligned(16)));     /* sp + 0x130 */
    f32 f20_x, f21_y, f22_scale;
    f32 diff;
    u8 *ctx_param3 = param3 + 8;
    s32 ret_val;

    /* Update time accumulator */
    *(f32 *)(param4 + 0xCC) += dt;

    /* Check flags at offset 0xA0 and 0xD0 (bit 1) */
    if ((*(u32 *)(param4 + 0xA0) & 2) && !(*(u32 *)(param4 + 0xD0) & 2)) {
        *(f32 *)(stack_buf + 0x80) = *(f32 *)(param4 + 0x28); /* 0x110 */
        *(f32 *)(stack_buf + 0x78) = *(f32 *)(param4 + 0x80); /* 0x108 */
        *(f32 *)(stack_buf + 0x7C) = *(f32 *)(param4 + 0x84); /* 0x10C */
        *(f32 *)(stack_buf + 0x70) = *(f32 *)(param4 + 0x20); /* 0x100 */
        *(f32 *)(stack_buf + 0x74) = *(f32 *)(param4 + 0x24); /* 0x104 */

        util_mem_copy(stack_buf, ctx_param3, 0x48);

        *(u128 *)(stack_buf + 0x50) = *(u128 *)(param4 + 0x00); /* sp+0xE0 */
        *(u128 *)(stack_buf + 0x60) = *(u128 *)(param4 + 0x10); /* sp+0xF0 */

        *(s32 *)(stack_buf + 0x84) = *(s32 *)(ctx_param3 + 0x48); /* 0x114 */
        hud_text_pool_spawn(param5, stack_buf);

        *(u32 *)(param4 + 0xD0) |= 2;
    }

    diff = *(f32 *)(param4 + 0xCC) - *(f32 *)(param4 + 0x90);

    if (diff <= 0.0f) {
        *(u128 *)&v_eval = *(u128 *)(param4 + 0x60);
        f20_x = *(f32 *)(param4 + 0x80);
        f21_y = *(f32 *)(param4 + 0x84);
        f22_scale = *(f32 *)(param4 + 0x94);
        ret_val = 2;
    } else if (diff > *(f32 *)(param4 + 0x9C)) {
        if ((*(u32 *)(param4 + 0xA0) & 4) && !(*(u32 *)(param4 + 0xD0) & 4)) {
            *(f32 *)(stack_buf + 0x80) = *(f32 *)(param4 + 0x58); /* 0x110 */
            *(f32 *)(stack_buf + 0x78) = *(f32 *)(param4 + 0x88); /* 0x108 */
            *(f32 *)(stack_buf + 0x7C) = *(f32 *)(param4 + 0x8C); /* 0x10C */
            *(f32 *)(stack_buf + 0x70) = *(f32 *)(param4 + 0x50); /* 0x100 */
            *(f32 *)(stack_buf + 0x74) = *(f32 *)(param4 + 0x54); /* 0x104 */

            util_mem_copy(stack_buf, ctx_param3, 0x48);

            *(u128 *)(stack_buf + 0x50) = *(u128 *)(param4 + 0x30);
            *(u128 *)(stack_buf + 0x60) = *(u128 *)(param4 + 0x40);

            *(s32 *)(stack_buf + 0x84) = *(s32 *)(ctx_param3 + 0x48);
            hud_text_pool_spawn(param5, stack_buf);

            *(u32 *)(param4 + 0xD0) |= 4;
        }

        if (*(u32 *)(param4 + 0xA0) & 1) {
            return 0;
        }

        *(u128 *)&v_eval = *(u128 *)(param4 + 0x70);
        f20_x = *(f32 *)(param4 + 0x88);
        f21_y = *(f32 *)(param4 + 0x8C);
        f22_scale = *(f32 *)(param4 + 0x98);
        ret_val = 1;
    } else {
        /*
         * VU0 / COP2 linear interpolation:
         *   v_eval = Lerp(param4+0x60, param4+0xB0, diff)
         */
        Vector4 *v_base = (Vector4 *)(param4 + 0x60);
        Vector4 *v_step = (Vector4 *)(param4 + 0xB0);

        v_eval.x = v_base->x + diff * v_step->x;
        v_eval.y = v_base->y + diff * v_step->y;
        v_eval.z = v_base->z + diff * v_step->z;
        v_eval.w = v_base->w + diff * v_step->w;

        ret_val = 2;

        f20_x = *(f32 *)(param4 + 0x80) + diff * *(f32 *)(param4 + 0xC0);
        f21_y = *(f32 *)(param4 + 0x84) + diff * *(f32 *)(param4 + 0xC4);
        f22_scale = *(f32 *)(param4 + 0x94) + diff * *(f32 *)(param4 + 0xC8);
    }

    f20_x += *(f32 *)(param2 + 0x18);
    f21_y += *(f32 *)(param2 + 0x1C);
    *out_x = f20_x;
    *out_y = f21_y;
    f22_scale *= *(f32 *)(param2 + 0x20);

    {
        char *str = *(char **)(ctx_param3 + 0x48);
        if (str != NULL && *str != '\0') {
            if (param6 != 0 || !(*(u32 *)(param4 + 0xA0) & 8)) {
                if (*(u32 *)(ctx_param3 + 0x4C) & 1) {
                    shadow_color.x = 0.0f;
                    shadow_color.y = 0.0f;
                    shadow_color.z = 0.0f;
                    shadow_color.w = 0.4f; /* 0x3ECCCCCD */

                    /* Offset position by 0.003f (0x3B449BA6) */
                    hud_draw_element(f20_x + 0.003f, f21_y + 0.003f, f22_scale, ctx_param3, &shadow_color);
                }
                hud_draw_element(f20_x, f21_y, f22_scale, ctx_param3, &v_eval);
            }
        }
    }

    return ret_val;
}
