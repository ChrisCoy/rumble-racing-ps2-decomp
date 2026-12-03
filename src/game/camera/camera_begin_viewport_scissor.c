/* @orig func_001557E0 0x001557E0 */
#include "ps2types.h"

/*
 * func_001557E0 (address 0x001557E0)
 *
 * Sets up graphics/render viewport and scissor rect from an input context or default,
 * updates display list / buffer registers, and submits rendering primitives.
 */

/* Callee declarations */
extern void gs_ot_select_layer(s32);
extern void gs_ot_set_mode(u8, f32);
extern void gs_ot_add_copy(u32, s32);
extern void render_flush_dirty_state(void);
extern void prim_draw(s32, void *, s32, s32, s32);
extern void prim_set_viewport_from_cam(void *);

/* Globals accessed via $gp offsets */
extern void *g_camera; /* 0x3b0($gp) */
extern u8 *g_render_state;  /* -0x7b50($gp) */
extern u8 *g_prim_ctx;  /* -0x6640($gp) */

void camera_begin_viewport_scissor(u8 *ctx) {
    f32 h_half;
    f32 y_max;
    f32 x_max;
    f32 x;
    u64 rect;
    u8 *gp_ba0;
    u8 *gp_0b0;
    f32 mat[12];

    if (ctx == NULL) {
        ctx = (u8 *)g_camera;
    }

    gs_ot_select_layer(0);
    gs_ot_set_mode(1, 0.0f);

    h_half = *(f32 *)(ctx + 0x43C) / 2.0f;
    y_max = (h_half + *(f32 *)(ctx + 0x44C)) - 1.0f;
    x = *(f32 *)(ctx + 0x438);
    x_max = (x + *(f32 *)(ctx + 0x428)) - 1.0f;

    rect = ((u64)(s32)y_max << 48) |
           ((u64)(s32)h_half << 32) |
           ((u64)(s32)x_max << 16) |
           ((u64)(s32)x);

    gp_ba0 = g_render_state;
    *(u64 *)(gp_ba0 + 0x290) = rect;
    *(u64 *)(gp_ba0 + 0x330) |= 0x400;
    *(u64 *)(gp_ba0 + 0x350) = rect;
    *(u64 *)(gp_ba0 + 0x3F0) |= 0x400;

    gp_0b0 = g_prim_ctx;
    *(s32 *)(gp_0b0 + 0x90) = 0;

    prim_set_viewport_from_cam(ctx);

    gp_ba0 = g_render_state;
    *(u64 *)(gp_ba0 + 0x590) = 0;
    *(u8 *)(gp_ba0 + 0x5A0) &= ~1;
    *(u64 *)(gp_ba0 + 0x600) |= 0x20000;

    *(u64 *)(gp_ba0 + 0x2C0) = 0x3180A;
    *(u64 *)(gp_ba0 + 0x330) |= 0x2000000;
    *(u64 *)(gp_ba0 + 0x380) = 0x3180A;
    *(u64 *)(gp_ba0 + 0x3F0) |= 0x2000000;

    render_flush_dirty_state();

    gp_ba0 = g_render_state;
    if (*(s32 *)(gp_ba0 + 0x608) != 0) {
        gs_ot_add_copy(*(s32 *)(gp_ba0 + 0x574), *(s32 *)((u8 *)(gp_ba0) + 0x608));
        *(s32 *)(gp_ba0 + 0x610) += *(s32 *)(gp_ba0 + 0x608);
        *(s32 *)(gp_ba0 + 0x574) = *(s32 *)(gp_ba0 + 0x570) +
                                   *(s32 *)(gp_ba0 + 0x614) * 160000 +
                                   *(s32 *)(gp_ba0 + 0x610) * 16;
        *(s32 *)(gp_ba0 + 0x608) = 0;
    }

    mat[0] = 0.0f;
    mat[1] = 0.0f;
    mat[2] = 0.0f;
    mat[3] = 1.0f;
    mat[4] = 1.0f;
    mat[5] = 1.0f;
    mat[6] = 0.0f;
    mat[7] = 1.0f;
    mat[8] = 0.0f;
    mat[9] = 0.0f;
    mat[10] = 0.0f;
    mat[11] = 1.0f;

    gp_0b0 = g_prim_ctx;
    *(f32 *)(gp_0b0 + 0xC0) = 0.0f;
    *(f32 *)(gp_0b0 + 0xC4) = 0.0f;
    *(f32 *)(gp_0b0 + 0xC8) = 0.0f;
    *(f32 *)(gp_0b0 + 0xCC) = 1.0f;

    prim_draw(6, mat, 0, 0, 2);

    gp_ba0 = g_render_state;
    *(u64 *)(gp_ba0 + 0x2C0) = 0x5180A;
    *(u64 *)(gp_ba0 + 0x330) |= 0x2000000;
    *(u64 *)(gp_ba0 + 0x380) = 0x5180A;
    *(u64 *)(gp_ba0 + 0x3F0) |= 0x2000000;

    render_flush_dirty_state();

    gp_ba0 = g_render_state;
    if (*(s32 *)(gp_ba0 + 0x608) != 0) {
        gs_ot_add_copy(*(s32 *)(gp_ba0 + 0x574), *(s32 *)((u8 *)(gp_ba0) + 0x608));
        *(s32 *)(gp_ba0 + 0x610) += *(s32 *)(gp_ba0 + 0x608);
        *(s32 *)(gp_ba0 + 0x574) = *(s32 *)(gp_ba0 + 0x570) +
                                   *(s32 *)(gp_ba0 + 0x614) * 160000 +
                                   *(s32 *)(gp_ba0 + 0x610) * 16;
        *(s32 *)(gp_ba0 + 0x608) = 0;
    }
}
