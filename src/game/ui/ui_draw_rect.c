/* @orig func_001A1CF0 0x001A1CF0 */
#include "ps2types.h"

/* Extern declarations for callees */
extern void gs_ot_select_layer(s32);
extern void gs_ot_set_mode(u8, f32);
extern void gs_ot_add_copy(u32, s32);
extern void render_flush_dirty_state(void);
extern void prim_update_matrices(void);
extern void prim_draw(s32, void *, void *, s32, s32);

/* Extern declarations for globals */
extern void *g_scene_mgr; /* D_001EB0A8 */
extern u8 *g_render_state;
extern u8 *g_prim_ctx;
extern f32 g_ui_scale_x;
extern f32 g_ui_scale_y;

/**
 * ui_draw_rect - draw a solid or alpha-blended 2D UI rectangle (r, g, b, x0, y0, x1, y1, mode) via prim_draw.
 *
 * Configures GS ALPHA/PRMODE/TEXA registers in g_render_state, flushes dirty state, and submits
 * a 2-vertex sprite primitive scaled by g_ui_scale_x / g_ui_scale_y.
 * 17 callers.
 * @orig func_001A1CF0
 */
void ui_draw_rect(s32 r, s32 g, s32 b, s32 x0, s32 y0, s32 x1, s32 y1, s32 mode) {
    f32 verts[8] __attribute__((aligned(16)));
    f32 colors[8] __attribute__((aligned(16)));
    f32 alpha;
    u8 *gp84b0;
    u8 *gp99c0;
    s32 unused;

    gs_ot_select_layer(*(s32 *)((u8 *)g_scene_mgr + 0x2344) - 1);
    gs_ot_set_mode(2, 0.0f);

    gp84b0 = g_render_state;
    if (mode < 0) {
        *(u64 *)(gp84b0 + 0x280) = 0x44;
        *(u64 *)(gp84b0 + 0x330) |= 0x40000;
        *(u64 *)(gp84b0 + 0x340) = 0x44;
        *(u64 *)(gp84b0 + 0x3f0) |= 0x40000;
    } else {
        *(u64 *)(gp84b0 + 0x280) = 0x48;
        *(u64 *)(gp84b0 + 0x330) |= 0x40000;
        *(u64 *)(gp84b0 + 0x340) = 0x48;
        *(u64 *)(gp84b0 + 0x3f0) |= 0x40000;
    }

    if (mode == 0) {
        *(u64 *)(gp84b0 + 0x590) = 8;
        *(u8 *)(gp84b0 + 0x5a0) = (*(u8 *)(gp84b0 + 0x5a0) & ~1) | 0;
        *(u64 *)(gp84b0 + 0x600) |= 0x20000;
    } else {
        *(u64 *)(gp84b0 + 0x590) = 0x48;
        *(u8 *)(gp84b0 + 0x5a0) = (*(u8 *)(gp84b0 + 0x5a0) & ~1) | 0;
        *(u64 *)(gp84b0 + 0x600) |= 0x20000;
    }

    *(u8 *)(gp84b0 + 0x5b0) = 0x40;
    *(u8 *)(gp84b0 + 0x5b4) = 0x80;
    *(u8 *)(gp84b0 + 0x5b1) = (*(u8 *)(gp84b0 + 0x5b1) & ~0x80) | 0;
    *(u64 *)(gp84b0 + 0x600) |= 0x80000;

    render_flush_dirty_state();

    gp84b0 = g_render_state;
    if (*(s32 *)(gp84b0 + 0x608) != 0) {
        gs_ot_add_copy(*(s32 *)(gp84b0 + 0x574), *(s32 *)((u8 *)(gp84b0) + 0x608));
        *(s32 *)(gp84b0 + 0x610) += *(s32 *)(gp84b0 + 0x608);
        *(s32 *)(gp84b0 + 0x574) = *(s32 *)(gp84b0 + 0x570) +
                                   *(s32 *)(gp84b0 + 0x614) * 160000 +
                                   *(s32 *)(gp84b0 + 0x610) * 16;
        *(s32 *)(gp84b0 + 0x608) = 0;
    }

    x0 = (s32)((f32)x0 + 0.5f);
    y0 = (s32)((f32)y0 + 0.5f);
    x1 = (s32)((f32)x1 + 0.5f);
    y1 = (s32)((f32)y1 + 0.5f);

    if (verts != NULL) {
        verts[0] = (f32)x0;
        verts[1] = (f32)y0;
        *(u32 *)&verts[2] = 0x3f800000;
        *(u32 *)&verts[3] = 0x3f800000;
        verts[4] = (f32)x1;
        verts[5] = (f32)y1;
        *(u32 *)&verts[6] = 0x3f800000;
        *(u32 *)&verts[7] = 0x3f800000;
    }

    colors[0] = (f32)r * 0.0019569471f;
    colors[1] = (f32)g * 0.0019569471f;
    colors[4] = colors[0];
    colors[5] = colors[1];
    colors[2] = (f32)b * 0.0019569471f;
    colors[6] = colors[2];

    if (mode == 1) {
        alpha = 0.35f;
    } else if (mode < 0) {
        alpha = ((f32)mode * -1.0f) / 512.0f;
    } else {
        alpha = 1.0f;
    }

    colors[3] = alpha;
    colors[7] = alpha;

    gp99c0 = g_prim_ctx;
    *(s32 *)(gp99c0 + 0x90) = 0;
    *(f32 *)(gp99c0 + 0xb4) = g_ui_scale_x * 0.001953125f;
    *(f32 *)(gp99c0 + 0xb8) = g_ui_scale_y * 0.0022296545f;

    prim_update_matrices();

    prim_draw(6, verts, colors, 0, 2);

    gp99c0 = g_prim_ctx;
    *(u32 *)(gp99c0 + 0xb4) = 0x3f800000;
    *(u32 *)(gp99c0 + 0xb8) = 0x3f800000;
    prim_update_matrices();
}
