/* @orig func_001CC410 0x001CC410 */
#include "ps2types.h"

/* Forward declaration / external prototypes */
extern void RR_GsSyncPathZero(void);
extern void render_reset_cursor(void);
extern void gs_ot_reset_frame(void);
extern void gs_ot_select_layer(s32);
extern void gs_ot_set_layer_offset(s32);
extern void gs_ot_set_mode(s32, f32);
extern void prim_set_screen(s32, s32, f32, f32);
extern void prim_set_viewport(s32, s32, s32, s32);
extern void render_flush_dirty_state(void);
extern void gs_ot_add_copy(u32, s32);
extern void gs_ot_kick(void);

extern u8 *g_render_state;
extern s16 D_001EF380;

/*
 * func_001CC410 (0x001CC410)
 *
 * Configures display/rendering context parameters and buffers,
 * updates buffer offsets, and triggers redraw/updates.
 */
void gfx_clear_frame_pass(void) {
    u8 *ctx;
    u64 val;
    s32 flag;
    u64 offset_val;

    RR_GsSyncPathZero();
    render_reset_cursor();
    gs_ot_reset_frame();
    gs_ot_select_layer(0);
    gs_ot_set_layer_offset(0);
    gs_ot_set_mode(1, 0.0f);

    ctx = g_render_state;
    val = 0x5180a;

    *(u8 *)(ctx + 0x2a4) &= ~1;
    *(u64 *)(ctx + 0x330) |= 0x1000;
    *(u8 *)(ctx + 0x364) &= ~1;
    *(u64 *)(ctx + 0x3f0) |= 0x1000;

    *(u64 *)(ctx + 0x2c0) = val;
    *(u64 *)(ctx + 0x330) |= 0x2000000;
    *(u64 *)(ctx + 0x380) = val;
    *(u64 *)(ctx + 0x3f0) |= 0x2000000;

    flag = (D_001EF380 == 0);
    offset_val = ((u64)(s32)(0x7900 + (flag * 8)) << 32) | 0x7000;

    *(u64 *)(ctx + 0x2e0) = offset_val;
    *(u64 *)(ctx + 0x330) |= 0x800000;
    *(u64 *)(ctx + 0x3a0) = offset_val;
    *(u64 *)(ctx + 0x3f0) |= 0x800000;

    prim_set_screen(0x200, 0xe0, 1.0f, 0.5f);
    prim_set_viewport(0, 0, 0x200, 0x1c0);
    render_flush_dirty_state();

    ctx = g_render_state;
    if (*(s32 *)(ctx + 0x608) != 0) {
        gs_ot_add_copy(*(s32 *)(ctx + 0x574), *(s32 *)((u8 *)(ctx) + 0x608));
        *(s32 *)(ctx + 0x610) += *(s32 *)(ctx + 0x608);
        *(s32 *)(ctx + 0x574) = *(s32 *)(ctx + 0x570) +
                               (*(s32 *)(ctx + 0x614) * 160000) +
                               (*(s32 *)(ctx + 0x610) << 4);
        *(s32 *)(ctx + 0x608) = 0;
    }

    gs_ot_kick();
    RR_GsSyncPathZero();
}
