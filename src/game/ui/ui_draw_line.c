/* @orig func_001A1780 0x001A1780 */
#include "ps2types.h"

/*
 * func_001A1780
 *
 * Renders / draws a 2D quad/sprite or line primitive with coordinates and color/alpha setup.
 */

extern void gs_ot_select_layer(s32);
extern void gs_ot_set_mode(s32, f32);
extern void render_flush_dirty_state(void);
extern void gs_ot_add_copy(u32, s32);
extern void prim_update_matrices(void);
extern void prim_draw(s32, void *, void *, s32, s32);

extern void *g_scene_mgr;
extern void *g_render_state;
extern void *g_prim_ctx;
extern f32 g_ui_scale_x;
extern f32 g_ui_scale_y;

void ui_draw_line(s32 r, s32 g, s32 b, s32 x0, s32 y0, s32 x1, s32 y1, s32 thickness, s32 alpha_mode) {
    f32 pos[8] __attribute__((aligned(16)));
    f32 col[8] __attribute__((aligned(16)));
    f32 alpha;
    u8 *ctx;
    u8 *glob;

    if (thickness > 1) {
        if (x0 == x1) {
            x1 += thickness;
        } else if (y0 == y1) {
            y1 += thickness;
        }
    }

    gs_ot_select_layer(*(s32 *)((u8 *)g_scene_mgr + 0x2344) - 1);
    gs_ot_set_mode(2, 0.0f);

    ctx = (u8 *)g_render_state;
    if (alpha_mode >= 0) {
        *(u64 *)(ctx + 0x280) = 0x48;
        *(u64 *)(ctx + 0x330) |= 0x40000;
        *(u64 *)(ctx + 0x340) = 0x48;
        *(u64 *)(ctx + 0x3f0) |= 0x40000;
    } else {
        *(u64 *)(ctx + 0x280) = 0x44;
        *(u64 *)(ctx + 0x330) |= 0x40000;
        *(u64 *)(ctx + 0x340) = 0x44;
        *(u64 *)(ctx + 0x3f0) |= 0x40000;
    }

    if (alpha_mode != 0) {
        *(u64 *)(ctx + 0x590) = 0x48;
        *(u8 *)(ctx + 0x5a0) = (*(u8 *)(ctx + 0x5a0) & ~1);
        *(u64 *)(ctx + 0x600) |= 0x20000;
    } else {
        *(u64 *)(ctx + 0x590) = 8;
        *(u8 *)(ctx + 0x5a0) = (*(u8 *)(ctx + 0x5a0) & ~1);
        *(u64 *)(ctx + 0x600) |= 0x20000;
    }

    *(u8 *)(ctx + 0x5b0) = 0x40;
    *(u8 *)(ctx + 0x5b4) = 0x80;
    *(u8 *)(ctx + 0x5b1) = (*(u8 *)(ctx + 0x5b1) & ~0x80);
    *(u64 *)(ctx + 0x600) |= 0x80000;

    render_flush_dirty_state();

    ctx = (u8 *)g_render_state;
    if (*(s32 *)(ctx + 0x608) != 0) {
        s32 a1;
        s32 a0;
        gs_ot_add_copy(*(s32 *)(ctx + 0x574), *(s32 *)((u8 *)(ctx) + 0x608));
        *(s32 *)(ctx + 0x610) += *(s32 *)(ctx + 0x608);

        a1 = *(s32 *)(ctx + 0x614);
        a0 = (a1 << 5) - a1;
        a1 = (a0 << 2) + a1;
        a0 = (a1 << 2) + a1;
        *(s32 *)(ctx + 0x574) = *(s32 *)(ctx + 0x570) + (a0 << 8) + (*(s32 *)(ctx + 0x610) << 4);
        *(s32 *)(ctx + 0x608) = 0;
    }

    pos[0] = (f32)(s32)((f32)x0 + 0.5f);
    pos[1] = (f32)(s32)((f32)y0 + 0.5f);
    pos[2] = 1.0f;
    pos[3] = 1.0f;
    pos[4] = (f32)(s32)((f32)x1 + 0.5f);
    pos[5] = (f32)(s32)((f32)y1 + 0.5f);
    pos[6] = 1.0f;
    pos[7] = 1.0f;

    col[0] = (f32)r * 0.0019569471f;
    col[1] = (f32)g * 0.0019569471f;
    col[2] = (f32)b * 0.0019569471f;

    col[4] = col[0];
    col[5] = col[1];
    col[6] = col[2];

    if (alpha_mode == 1) {
        alpha = 0.35f;
    } else if (alpha_mode < 0) {
        alpha = ((f32)alpha_mode * -1.0f) / 512.0f;
    } else {
        alpha = 1.0f;
    }

    col[3] = alpha;
    col[7] = alpha;

    glob = (u8 *)g_prim_ctx;
    *(s32 *)(glob + 0x90) = 0;
    *(f32 *)(glob + 0xb4) = g_ui_scale_x * 0.001953125f;
    *(f32 *)(glob + 0xb8) = g_ui_scale_y * 0.0022296545f;

    prim_update_matrices();

    prim_draw(thickness > 1 ? 6 : 1, pos, col, 0, 2);

    glob = (u8 *)g_prim_ctx;
    *(f32 *)(glob + 0xb4) = 1.0f;
    *(f32 *)(glob + 0xb8) = 1.0f;

    prim_update_matrices();
}
