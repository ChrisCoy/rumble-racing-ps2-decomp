/* @orig func_001CC950 0x001CC950 */
#include "ps2types.h"

/* Unknown callees */
extern void gs_swap_buffers(void);
extern void gs_wait_vsync(void);
extern void pad_poll_all(void);
extern void gs_ot_reset_frame(void);
extern void gs_ot_select_layer(s32);
extern void gs_ot_set_layer_offset(s32);
extern void gs_ot_set_mode(u8, f32);
extern void gs_ot_add_copy(u32, s32);
extern void gs_ot_kick(void);
extern void RR_GsSyncPathZero(void);
extern void render_reset_cursor(void);
extern void render_flush_dirty_state(void);
extern void prim_reset_buffer(void);
extern void prim_draw(u32, void *, u32, u32, u32);
extern void prim_set_viewport(u32, u32, u32, u32);

/* Global structures / pointers */
extern u8 *g_prim_ctx; /* gp-relative -0x6640 */
extern u8 *g_render_state; /* gp-relative -0x7b50 */

/**
 * gfx_screen_fade_loop - run a screen-fade / buffer-update transition loop.
 * `mode` selects the fade target (511x223 scissor without buffer swap vs
 * 511x447 scissor with buffer swap each pass); `frames` is 0 for a quick
 * 1-2 frame fade, non-zero for a 30-frame fade. Writes GS register shadows
 * into g_render_state and submits one prim per pass.
 */
void gfx_screen_fade_loop(s32 mode, s32 frames) {
    f32 fade_color[4];
    f32 quad[8];
    u8 *prim_ctx;
    u8 *render_state;
    s32 frame_count;
    s32 i;
    u64 packedCoords;

    gs_ot_select_layer(0);
    gs_ot_set_layer_offset(0);
    gs_ot_set_mode(1, 0.0f);

    fade_color[0] = 0.0f;
    fade_color[1] = 0.0f;
    fade_color[2] = 0.0f;
    if (frames == 0) {
        fade_color[3] = 0.0f;
    } else {
        fade_color[3] = 0.39f; /* 0x3ec7ae14 */
    }

    /* Access global context pointer at -0x6640($gp) */
    prim_ctx = g_prim_ctx;
    if (fade_color != NULL) {
        *(f32 *)(prim_ctx + 0xc0) = 0.0f;
        *(f32 *)(prim_ctx + 0xc4) = 0.0f;
        *(f32 *)(prim_ctx + 0xc8) = 0.0f;
        *(f32 *)(prim_ctx + 0xcc) = fade_color[3];
    } else {
        *(f32 *)(prim_ctx + 0xc0) = 0.5f;
        *(f32 *)(prim_ctx + 0xc4) = 0.5f;
        *(f32 *)(prim_ctx + 0xc8) = 0.5f;
        *(f32 *)(prim_ctx + 0xcc) = 1.0f;
    }

    *(u32 *)(prim_ctx + 0x90) = 0;

    quad[0] = 0.0f;
    quad[1] = 0.0f;
    quad[2] = 1.0f;
    quad[3] = 1.0f;
    quad[4] = 1.0f;
    quad[5] = 1.0f;
    quad[6] = 1.0f;
    quad[7] = 1.0f;

    prim_set_viewport(0, 0, 0x200, 0x1c0);
    RR_GsSyncPathZero();

    if (frames == 0) {
        if (mode != 0) {
            frame_count = 2;
        } else {
            frame_count = 1;
        }
    } else {
        frame_count = 30;
    }

    for (i = 0; i < frame_count; i++) {
        gs_ot_reset_frame();
        render_reset_cursor();
        prim_reset_buffer();

        render_state = g_render_state;

        if (mode != 0) {
            /* (0.0, 511.0, 0.0, 223.0) packed into 64-bit int */
            packedCoords = 0x00df000001ff0000ULL;
        } else {
            /* (0.0, 511.0, 0.0, 447.0) packed into 64-bit int */
            packedCoords = 0x01bf000001ff0000ULL;
        }

        *(u64 *)(render_state + 0x290) = packedCoords;
        *(u64 *)(render_state + 0x330) |= 0x400ULL;
        *(u64 *)(render_state + 0x350) = packedCoords;
        *(u64 *)(render_state + 0x3f0) |= 0x400ULL;

        *(u64 *)(render_state + 0x280) = 0x89ULL;
        *(u64 *)(render_state + 0x330) |= 0x40000ULL;
        *(u64 *)(render_state + 0x340) = 0x89ULL;
        *(u64 *)(render_state + 0x3f0) |= 0x40000ULL;

        *(u64 *)(render_state + 0x590) = 0x40ULL;
        *(u8 *)(render_state + 0x5a0) = (*(u8 *)(render_state + 0x5a0) & ~1) | 0;
        *(u64 *)(render_state + 0x600) |= 0x20000ULL;

        *(u64 *)(render_state + 0x2c0) = 0x3180aULL;
        *(u64 *)(render_state + 0x330) |= 0x2000000ULL;
        *(u64 *)(render_state + 0x380) = 0x3180aULL;
        *(u64 *)(render_state + 0x3f0) |= 0x2000000ULL;

        render_flush_dirty_state();

        render_state = g_render_state;
        if (*(s32 *)(render_state + 0x608) != 0) {
            gs_ot_add_copy(*(u32 *)(render_state + 0x574), *(s32 *)((u8 *)(render_state) + 0x608));
            *(s32 *)(render_state + 0x610) += *(s32 *)(render_state + 0x608);
            *(s32 *)(render_state + 0x574) = *(s32 *)(render_state + 0x570) +
                                           *(s32 *)(render_state + 0x614) * 160000 +
                                           *(s32 *)(render_state + 0x610) * 16;
            *(s32 *)(render_state + 0x608) = 0;
        }

        prim_draw(6, quad, 0, 0, 2);
        pad_poll_all();

        if (mode == 0) {
            gs_wait_vsync();
        }

        gs_ot_kick();
        RR_GsSyncPathZero();

        if (mode != 0) {
            gs_swap_buffers();
        }
    }

    gs_ot_reset_frame();
    render_reset_cursor();

    render_state = g_render_state;
    *(u64 *)(render_state + 0x2c0) = 0x5180aULL;
    *(u64 *)(render_state + 0x330) |= 0x2000000ULL;
    *(u64 *)(render_state + 0x380) = 0x5180aULL;
    *(u64 *)(render_state + 0x3f0) |= 0x2000000ULL;

    render_flush_dirty_state();

    render_state = g_render_state;
    if (*(s32 *)(render_state + 0x608) != 0) {
        gs_ot_add_copy(*(u32 *)(render_state + 0x574), *(s32 *)((u8 *)(render_state) + 0x608));
        *(s32 *)(render_state + 0x610) += *(s32 *)(render_state + 0x608);
        *(s32 *)(render_state + 0x574) = *(s32 *)(render_state + 0x570) +
                                       *(s32 *)(render_state + 0x614) * 160000 +
                                       *(s32 *)(render_state + 0x610) * 16;
        *(s32 *)(render_state + 0x608) = 0;
    }

    gs_ot_kick();
    RR_GsSyncPathZero();
}
