/* @orig func_001BE750 0x001BE750 */
#include "ps2types.h"

/* Unknown functions */
extern void gs_ot_select_layer(s32); /* func_0012C1B0 */
extern void gs_ot_set_mode(u8 flag, f32 value); /* func_0012C270 */
extern void gs_ot_add_copy(u32, s32); /* func_0012C340 */
extern void render_load_matrix_block(void *); /* func_0012DDA0 */
extern void render_flush_dirty_state(void); /* func_0012DF70 */
extern void camera_set_model_matrix(void *, void *); /* func_00154E30 */
extern void camera_update_frustum_planes(void *a0, s32 a1); /* naked callee (declared void) reads $a0,$a1 */

/* Global pointer at -0x7b50($gp) -> 0x001E9BA0 */
extern u8 *g_render_state; /* D_001E9BA0 */

/*
 * func_001BE750:
 * Initializes matrices / transform state and flags in the global context
 * based on input structure data.
 */
static void copy_or_ident_mat(u8 *dst, const u8 *src) {
    u128 *d = (u128 *)dst;
    if (src != NULL) {
        const u128 *s = (const u128 *)src;
        d[0] = s[0];
        d[1] = s[1];
        d[2] = s[2];
        d[3] = s[3];
    } else {
        d[0] = (u128){0x3f800000ULL, 0};
        d[1] = (u128){0x3f800000ULL << 32, 0};
        d[2] = (u128){0, 0x3f800000ULL};
        d[3] = (u128){0, 0x3f800000ULL << 32};
    }
}

void fx_ribbon_render_setup(u8 *param_1)
{
    u8 *gp_obj;
    s32 val;
    f32 fval;
    s32 ival;

    gs_ot_select_layer(1);
    gs_ot_set_mode(2, 0.0f);
    camera_set_model_matrix(param_1, param_1 + 0x2C0);

    /* First 4x4 matrix or identity */
    copy_or_ident_mat((u8 *)GP32(-0x7B50), param_1);

    gp_obj = g_render_state;
    *(u64 *)(gp_obj + 0x600) |= 1;
    if (gp_obj[0x40] != 1) {
        gp_obj[0x40] = 1;
        *(u64 *)(gp_obj + 0x600) |= 1;
    }

    /* Second 4x4 matrix or identity */
    copy_or_ident_mat((u8 *)GP32(-0x7B50) + 0x50, param_1 ? param_1 + 0x80 : NULL);

    gp_obj = g_render_state;
    *(u64 *)(gp_obj + 0x600) |= 2;
    if (gp_obj[0x90] != 1) {
        gp_obj[0x90] = 1;
        *(u64 *)(gp_obj + 0x600) |= 2;
    }

    /* Third 4x4 matrix or identity */
    copy_or_ident_mat((u8 *)GP32(-0x7B50) + 0xF0, param_1 ? param_1 + 0x100 : NULL);

    gp_obj = g_render_state;
    *(u64 *)(gp_obj + 0x600) |= 8;
    if (gp_obj[0x130] != 1) {
        gp_obj[0x130] = 1;
        *(u64 *)(gp_obj + 0x600) |= 8;
    }

    camera_update_frustum_planes(param_1, 0);
    render_load_matrix_block(param_1);

    gp_obj = g_render_state;
    *(u64 *)(gp_obj + 0x280) = 0x48;
    *(u64 *)(gp_obj + 0x330) |= 0x40000;
    *(u64 *)(gp_obj + 0x340) = 0x48;
    *(u64 *)(gp_obj + 0x3F0) |= 0x40000;

    gp_obj = g_render_state;
    gp_obj[0x2A4] = (gp_obj[0x2A4] & ~1) | 1;
    *(u64 *)(gp_obj + 0x330) |= 0x1000;
    gp_obj[0x364] = (gp_obj[0x364] & ~1) | 1;
    *(u64 *)(gp_obj + 0x3F0) |= 0x1000;

    gp_obj = g_render_state;
    *(u64 *)(gp_obj + 0x590) = 0x48;
    gp_obj[0x5A0] = (gp_obj[0x5A0] & ~1) | 0;   /* andi a2,$zero,1 = 0 (0x1BE9B0): field CLEARED */
    *(u64 *)(gp_obj + 0x600) |= 0x20000;

    *(u32 *)(gp_obj + 0x58C) = 0;
    *(u64 *)(gp_obj + 0x600) |= 0x200;
    *(u32 *)(gp_obj + 0x588) = 0;
    *(u64 *)(gp_obj + 0x600) |= 0x100;
    *(u64 *)(gp_obj + 0x600) |= 0x80000000ULL;

    fval = *(f32 *)(param_1 + 0x5B8) * 16.0f;
    ival = (s32)fval;
    val = *(s32 *)(param_1 + 0x5B4);

    gp_obj = g_render_state;
    *(u64 *)(gp_obj + 0x320) = ((u64)(u32)ival << 32) | (((u64)(u32)val << 19) | 0x16C);
    *(u64 *)(gp_obj + 0x330) |= 0x4000;

    render_flush_dirty_state();

    gp_obj = g_render_state;
    if (*(u32 *)(gp_obj + 0x608) != 0) {
        gs_ot_add_copy(*(u32 *)(gp_obj + 0x574), *(s32 *)((u8 *)(gp_obj) + 0x608));
        gp_obj = g_render_state;
        *(u32 *)(gp_obj + 0x610) += *(u32 *)(gp_obj + 0x608);

        *(u32 *)(gp_obj + 0x574) = *(u32 *)(gp_obj + 0x570) +
                                   *(u32 *)(gp_obj + 0x614) * 160000 +
                                   (*(u32 *)(gp_obj + 0x610) << 4);

        *(u32 *)(gp_obj + 0x608) = 0;
    }
}
