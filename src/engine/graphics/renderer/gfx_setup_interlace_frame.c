/* @orig func_001C4E90 0x001C4E90 */
#include "ps2types.h"

/*
 * func_001C4E90 (0x001C4E90):
 * Configures display/drawing buffers and DMA/GIF packets or registers,
 * sets up frame context parameters, and advances drawing packet offsets.
 */

extern void gs_ot_select_layer(s32 arg0);
extern void gs_ot_set_mode(u8, f32);
extern void gs_ot_add_copy(u32, s32);
extern void render_flush_dirty_state(void);

extern s16 D_001EF380;
extern u8 *g_render_state;

void gfx_setup_interlace_frame(u8 *param_1)
{
    u64 v0;
    u64 val;
    s32 cond;
    u8 *ctx;
    u8 *ctx_b;
    s32 unk_608;

    gs_ot_select_layer(0);
    gs_ot_set_mode(1, 0.0f);

    cond = (D_001EF380 == 0);
    val = ((u64)(0x7900 + cond * 8) << 32) | 0x7000;

    ctx = g_render_state;
    ctx_b = ctx + 0x340;

    *(u64 *)(ctx + 0x2e0) = val;
    *(u64 *)(ctx + 0x330) |= 0x800000ULL;
    *(u64 *)(ctx_b + 0x60) = val;
    *(u64 *)(ctx_b + 0xb0) |= 0x800000ULL;

    v0 = ((u64)(s32)(*(f32 *)(param_1 + 0x5b8) * 16.0f) << 32) |
         ((u64)*(s32 *)(param_1 + 0x5b4) << 19) | 0x16c;
    ctx = g_render_state;
    *(u64 *)(ctx + 0x320) = v0;
    *(u64 *)(ctx + 0x330) |= 0x4000ULL;

    val = ((u64)(s32)(16.0f * *(f32 *)(param_1 + 0x5b8)) << 32) |
          ((u64)*(s32 *)(param_1 + 0x5b4) << 19) | 0x160;
    ctx = g_render_state;
    *(u64 *)(ctx + 0x3e0) = val;
    *(u64 *)(ctx + 0x3f0) |= 0x4000ULL;

    ctx = g_render_state;
    ctx_b = ctx + 0x340;
    *(u64 *)(ctx + 0x2c0) = 0x5180aULL;
    *(u64 *)(ctx + 0x330) |= 0x2000000ULL;
    *(u64 *)(ctx_b + 0x40) = 0x5180aULL;
    *(u64 *)(ctx_b + 0xb0) |= 0x2000000ULL;

    render_flush_dirty_state();

    ctx = g_render_state;
    unk_608 = *(s32 *)(ctx + 0x608);
    if (unk_608 != 0) {
        gs_ot_add_copy(*(s32 *)(ctx + 0x574), *(s32 *)((u8 *)(ctx) + 0x608));
        ctx = g_render_state;
        *(s32 *)(ctx + 0x610) += *(s32 *)(ctx + 0x608);
        ctx = g_render_state;
        *(s32 *)(ctx + 0x574) = *(s32 *)(ctx + 0x570) +
                                *(s32 *)(ctx + 0x614) * 160000 +
                                (*(s32 *)(ctx + 0x610) << 4);
        ctx = g_render_state;
        *(s32 *)(ctx + 0x608) = 0;
    }

    gs_ot_select_layer(1);
    gs_ot_set_mode(1, 0.0f);

    ctx = g_render_state;
    ctx_b = ctx + 0x340;
    *(u64 *)(ctx + 0x2c0) = 0x5180bULL;
    *(u64 *)(ctx + 0x330) |= 0x2000000ULL;
    *(u64 *)(ctx_b + 0x40) = 0x5180bULL;
    *(u64 *)(ctx_b + 0xb0) |= 0x2000000ULL;

    render_flush_dirty_state();

    ctx = g_render_state;
    unk_608 = *(s32 *)(ctx + 0x608);
    if (unk_608 != 0) {
        gs_ot_add_copy(*(s32 *)(ctx + 0x574), *(s32 *)((u8 *)(ctx) + 0x608));
        ctx = g_render_state;
        *(s32 *)(ctx + 0x610) += *(s32 *)(ctx + 0x608);
        ctx = g_render_state;
        *(s32 *)(ctx + 0x574) = *(s32 *)(ctx + 0x570) +
                                *(s32 *)(ctx + 0x614) * 160000 +
                                (*(s32 *)(ctx + 0x610) << 4);
        ctx = g_render_state;
        *(s32 *)(ctx + 0x608) = 0;
    }
}
