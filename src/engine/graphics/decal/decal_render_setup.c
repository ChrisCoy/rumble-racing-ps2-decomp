/* @orig func_001CF0F0 0x001CF0F0 */
#include "ps2types.h"

/*
 * func_001CF0F0:
 * Target 0x001CF0F0 (276 instructions) in Rumble Racing (SLUS_201.74).
 * Updates render/viewport state, matrices, and audio/graphics buffer pointers.
 */

extern void gs_ot_select_layer(s32); /* func_0012C1B0 */
extern void gs_ot_set_mode(u8, f32); /* func_0012C270 */
extern void gs_ot_add_copy(u32, s32); /* func_0012C340 */
extern void render_load_matrix_block(void *); /* func_0012DDA0 */
extern void render_flush_dirty_state(void); /* func_0012DF70 */
extern void camera_set_model_matrix(void *obj, void *mtx); /* func_00154E30 */
extern void camera_update_frustum_planes(void *p, s32 x); /* func_00155B60 */

extern u8 *g_render_state; /* D_001E9BA0 */

typedef struct {
    u128 row[4];
} Matrix4x4;

/* The render state is double-buffered: func_0012DF70 swaps D_001E9BA0 (gp-0x7b50), so re-read it at every use
 * like the original (lw -0x7b50($gp) before each access), never cache it across calls. */
#define gp_obj (*(u8 *volatile *)&g_render_state)

void decal_render_setup(u8 *param_1) {
    f32 orig_f38;
    f32 new_f38;

    gs_ot_select_layer(1);
    gs_ot_set_mode(2, 0.0f);

    *(u64 *)(gp_obj + 0x590) = 0x258;

    gp_obj[0x5A0] = (gp_obj[0x5A0] & (u8)~1) | 0;   /* andi t1,$zero,1 = 0: 1-bit field CLEARED (0x1CF120) */

    *(u64 *)(gp_obj + 0x600) |= 0x20000;
    *(u64 *)(gp_obj + 0x2C0) = 0x50000;
    *(u64 *)(gp_obj + 0x330) |= 0x2000000;
    *(u64 *)(gp_obj + 0x380) = 0x50000;
    *(u64 *)(gp_obj + 0x3F0) |= 0x2000000;
    *(u64 *)(gp_obj + 0x280) = 0x44;
    *(u64 *)(gp_obj + 0x330) |= 0x40000;
    *(u64 *)(gp_obj + 0x340) = 0x44;
    *(u64 *)(gp_obj + 0x3F0) |= 0x40000;

    {
        s32 val_5b4 = *(s32 *)(param_1 + 0x5B4);
        f32 val_5b8 = *(f32 *)(param_1 + 0x5B8);
        s32 converted = (s32)(16.0f * val_5b8);
        u64 combined = ((u64)(s64)converted << 32) | ((u64)(u32)val_5b4 << 19) | 0x60;
        *(u64 *)(gp_obj + 0x3E0) = combined;
    }

    *(u64 *)(gp_obj + 0x3F0) |= 0x4000;
    *(u32 *)(gp_obj + 0x588) = 0;
    *(u64 *)(gp_obj + 0x600) |= 0x100;
    *(u32 *)(gp_obj + 0x58C) = 0;
    *(u64 *)(gp_obj + 0x600) |= 0x200;

    camera_set_model_matrix(param_1, 0);

    orig_f38 = *(f32 *)(param_1 + 0x38);
    new_f38 = orig_f38 + (*(f32 *)(param_1 + 0x468) * 0.0032786885f * 40.0f);

    if (param_1 != NULL) {
        *(f32 *)(param_1 + 0x38) = new_f38;
        *(Matrix4x4 *)gp_obj = *(Matrix4x4 *)param_1;
    } else {
        static const Matrix4x4 s_identity = {
            .row = {
                (u128){0x3F800000ULL, 0},
                (u128){0x3F800000ULL << 32, 0},
                (u128){0, 0x3F800000ULL},
                (u128){0, 0x3F800000ULL << 32}
            }
        };
        *(Matrix4x4 *)gp_obj = s_identity;
    }

    *(u64 *)(gp_obj + 0x600) |= 1;
    if (gp_obj[0x40] != 1) {
        gp_obj[0x40] = 1;
        *(u64 *)(gp_obj + 0x600) |= 1;
    }

    *(f32 *)(param_1 + 0x38) = orig_f38;

    if (param_1 + 0x80 != NULL) {
        *(Matrix4x4 *)(gp_obj + 0x50) = *(Matrix4x4 *)(param_1 + 0x80);
    } else {
        static const Matrix4x4 s_identity2 = {
            .row = {
                (u128){0x3F800000ULL, 0},
                (u128){0x3F800000ULL << 32, 0},
                (u128){0, 0x3F800000ULL},
                (u128){0, 0x3F800000ULL << 32}
            }
        };
        *(Matrix4x4 *)(gp_obj + 0x50) = s_identity2;
    }

    *(u64 *)(gp_obj + 0x600) |= 2;
    if (gp_obj[0x90] != 1) {
        gp_obj[0x90] = 1;
        *(u64 *)(gp_obj + 0x600) |= 2;
    }

    if (param_1 + 0x100 != NULL) {
        *(Matrix4x4 *)(gp_obj + 0xF0) = *(Matrix4x4 *)(param_1 + 0x100);
    } else {
        static const Matrix4x4 s_identity3 = {
            .row = {
                (u128){0x3F800000ULL, 0},
                (u128){0x3F800000ULL << 32, 0},
                (u128){0, 0x3F800000ULL},
                (u128){0, 0x3F800000ULL << 32}
            }
        };
        *(Matrix4x4 *)(gp_obj + 0xF0) = s_identity3;
    }

    *(u64 *)(gp_obj + 0x600) |= 8;
    if (gp_obj[0x130] != 1) {
        gp_obj[0x130] = 1;
        *(u64 *)(gp_obj + 0x600) |= 8;
    }

    camera_update_frustum_planes(param_1, 0);
    render_load_matrix_block(param_1);

    *(u64 *)(gp_obj + 0x600) |= (1ULL << 31);
    gp_obj[0x2A4] = (gp_obj[0x2A4] & (u8)~1) | 1;
    *(u64 *)(gp_obj + 0x330) |= 0x1000;
    gp_obj[0x364] = (gp_obj[0x364] & (u8)~1) | 1;
    *(u64 *)(gp_obj + 0x3F0) |= 0x1000;

    render_flush_dirty_state();

    if (*(s32 *)(gp_obj + 0x608) != 0) {
        s32 factor;
        s32 term;

        gs_ot_add_copy(*(s32 *)(gp_obj + 0x574), *(s32 *)((u8 *)(gp_obj) + 0x608));

        *(s32 *)(gp_obj + 0x610) += *(s32 *)(gp_obj + 0x608);

        factor = *(s32 *)(gp_obj + 0x614);
        term = factor * 31;
        factor = term * 4 + factor;
        term = factor * 4 + factor;
        term <<= 8;

        *(s32 *)(gp_obj + 0x574) = *(s32 *)(gp_obj + 0x570) + term + (*(s32 *)(gp_obj + 0x610) << 4);
        *(s32 *)(gp_obj + 0x608) = 0;
    }
}
#undef gp_obj
