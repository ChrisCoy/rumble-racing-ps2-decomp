/* @orig func_001D7310 0x001D7310 */
#include "ps2types.h"

/* Forward declarations of callees */
extern void text_set_clip_rect(u32 a0, u32 a1, u32 a2, u32 a3);
extern void text_set_clip_from_cam(void *a0);
extern void text_set_advance_scale(f32 f12);
extern void gs_ot_select_layer(s32 a0);
extern void gs_ot_set_mode(s32 a0, f32 f12);
extern void gs_ot_add_copy(u32, s32);
extern void render_flush_dirty_state(void);
extern void prim_set_viewport(u32 a0, u32 a1, u32 a2, u32 a3);

/* Extern global data references */
extern void **g_scene_mgr; /* GP - 0x6648 */
extern u8 *g_prim_ctx;   /* GP - 0x6640 */
extern u8 *g_render_state;   /* GP - 0x7B50 */

/**
 * func_001D7310 - Configures display / rendering parameters, viewport rects,
 * and updates audio/video stream or buffer positioning state.
 */
void hud_begin_player_pass(void) {
    u8 *state = *(u8 **)(g_scene_mgr[1]);
    u8 *ctx;
    f32 h_half;
    f32 y_off;
    f32 x_base;
    f32 x_total;
    s32 x0, x1, y0, y1;
    u64 rect_packed;
    f32 rate;
    s32 step;
    s32 scaled_val;
    u64 val64;

    text_set_clip_from_cam(state);
    text_set_advance_scale(1.0f);
    gs_ot_select_layer(1);
    gs_ot_set_mode(2, 0.0f);

    h_half = *(f32 *)(state + 0x43C) / 2.0f;
    y_off = (h_half + *(f32 *)(state + 0x44C)) - 1.0f;
    x_base = *(f32 *)(state + 0x438);
    x_total = (x_base + *(f32 *)(state + 0x428)) - 1.0f;

    x0 = (s32)x_base;
    x1 = (s32)x_total;
    y0 = (s32)h_half;
    y1 = (s32)y_off;

    rect_packed = ((u64)(s64)x0) |
                  (((u64)(s64)x1) << 16) |
                  (((u64)(s64)y0) << 32) |
                  (((u64)(s64)y1) << 48);

    ctx = g_render_state;
    *(u64 *)(ctx + 0x290) = rect_packed;
    *(u64 *)(ctx + 0x330) |= 0x400ULL;
    *(u64 *)(ctx + 0x350) = rect_packed;
    *(u64 *)(ctx + 0x3F0) |= 0x400ULL;

    *(u32 *)(g_prim_ctx + 0x90) = 0;

    prim_set_viewport(0, 0, 0x200, 0x1C0);
    text_set_clip_rect(0, 0, 0x200, 0x1C0);

    rate = *(f32 *)(state + 0x5B8) * 16.0f;
    step = *(s32 *)(state + 0x5B4);
    scaled_val = (s32)rate;

    val64 = (((u64)(s64)step) << 19) |
            (((u64)(s64)scaled_val) << 32) |
            0x160ULL;

    ctx = g_render_state;
    *(u64 *)(ctx + 0x3E0) = val64;
    *(u64 *)(ctx + 0x3F0) |= 0x4000ULL;

    ctx = g_render_state;
    *(u64 *)(ctx + 0x280) = 0x44ULL;
    *(u64 *)(ctx + 0x330) |= 0x40000ULL;
    *(u64 *)(ctx + 0x340) = 0x44ULL;
    *(u64 *)(ctx + 0x3F0) |= 0x40000ULL;

    render_flush_dirty_state();

    ctx = g_render_state;
    if (*(s32 *)(ctx + 0x608) != 0) {
        s32 count;
        s32 stride_idx;

        gs_ot_add_copy(*(s32 *)(ctx + 0x574), *(s32 *)((u8 *)(ctx) + 0x608));

        ctx = g_render_state;
        *(s32 *)(ctx + 0x610) += *(s32 *)(ctx + 0x608);

        ctx = g_render_state;
        stride_idx = *(s32 *)(ctx + 0x614);
        count = *(s32 *)(ctx + 0x610);

        /* 160000 = (stride_idx * 31 * 4 + stride_idx) * 5 * 256 */
        *(s32 *)(ctx + 0x574) = *(s32 *)(ctx + 0x570) + (stride_idx * 160000) + (count << 4);

        ctx = g_render_state;
        *(s32 *)(ctx + 0x608) = 0;
    }
}
