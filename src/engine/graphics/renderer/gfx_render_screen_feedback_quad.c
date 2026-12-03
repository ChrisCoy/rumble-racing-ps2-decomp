/* @orig func_001BA530 0x001BA530 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern void gs_ot_select_layer(s32);
extern void gs_ot_set_layer_offset(s32);
extern void gs_ot_set_mode(u8, f32);
extern void gs_ot_add_copy(u32, s32);
extern void render_flush_dirty_state(void);
extern void prim_draw(s32, void *, u32, u32, s32);
extern void prim_set_viewport(u32, u32, s32, s32);

/*
 * External Globals
 */
extern u8 *g_scene_mgr;
extern u8 *g_prim_ctx;
extern u8 *g_render_state;

/*
 * Structure for UV / Quad coordinates stored on stack
 */
struct TexCoordQuad {
    f32 u0, v0;
    f32 s0, t0;
    f32 u1, v1;
    f32 s1, t1;
};

/**
 * func_001BA530 - Configures texture coordinates, GS packet/context registers,
 * and kicks drawing/rendering for HUD/UI elements.
 */
void gfx_render_screen_feedback_quad(s32 param_1, s32 param_2) {
    f32 u0, v0, u1, v1;
    struct TexCoordQuad coords;
    u128 zero_vec;
    u64 val_2d0;
    u8 *ctx = g_render_state;
    s32 shift_val;

    if (param_2 == 0) {
        u0 = 0.0f;
        v0 = 0.0f;
        u1 = 1.0f;
        v1 = 1.0f;
        gs_ot_set_layer_offset(0);
        gs_ot_select_layer(1);
    } else {
        u8 *sub_ptr = *(u8 **)(g_scene_mgr + 4);
        u8 *data = *(u8 **)sub_ptr;
        f32 base_x = *(f32 *)(data + 0x438);
        f32 base_y = *(f32 *)(data + 0x43c);
        f32 size_w = *(f32 *)(data + 0x428);
        f32 size_h = *(f32 *)(data + 0x42c);

        u0 = base_x * 0.001953125f;
        u1 = (base_x + size_w) * 0.001953125f;
        v0 = base_y * 0.002232143f;
        v1 = (base_y + size_h) * 0.002232143f;
        gs_ot_select_layer(1);
    }

    gs_ot_set_mode(2, 0.0f);

    shift_val = (param_1 == 0) ? 0 : 0x700;
    val_2d0 = (u64)(shift_val >> 5) | 0xFFFFFF00080000ULL;

    *(u64 *)(ctx + 0x2D0) = val_2d0;
    *(u64 *)(ctx + 0x330) |= 0x400000ULL;
    *(u64 *)(ctx + 0x390) = val_2d0;
    *(u64 *)(ctx + 0x3F0) |= 0x400000ULL;

    *(u8 *)(ctx + 0x2A4) = (*(u8 *)(ctx + 0x2A4) & ~1) | 1;
    *(u64 *)(ctx + 0x330) |= 0x1000ULL;
    *(u8 *)(ctx + 0x364) = (*(u8 *)(ctx + 0x364) & ~1) | 1;
    *(u64 *)(ctx + 0x3F0) |= 0x1000ULL;

    *(u64 *)(ctx + 0x2C0) = 0x3180BULL;
    *(u64 *)(ctx + 0x330) |= 0x2000000ULL;
    *(u64 *)(ctx + 0x380) = 0x3180BULL;
    *(u64 *)(ctx + 0x3F0) |= 0x2000000ULL;

    *(u64 *)(ctx + 0x590) = 0x40ULL;
    *(u8 *)(ctx + 0x5A0) = *(u8 *)(ctx + 0x5A0) & ~1;
    *(u64 *)(ctx + 0x600) |= 0x20000ULL;

    *(u64 *)(ctx + 0x280) = 0xAAULL;
    *(u64 *)(ctx + 0x330) |= 0x40000ULL;
    *(u64 *)(ctx + 0x340) = 0xAAULL;
    *(u64 *)(ctx + 0x3F0) |= 0x40000ULL;

    coords.u0 = u0;
    coords.v0 = v0;
    coords.s0 = 1.0f;
    coords.t0 = 1.0f;
    coords.u1 = u1;
    coords.v1 = v1;
    coords.s1 = 1.0f;
    coords.t1 = 1.0f;

    prim_set_viewport(0, 0, 0x200, 0x1C0);

    zero_vec = (u128){0, 0};
    *(u128 *)(g_prim_ctx + 0xC0) = zero_vec;
    *(u32 *)(g_prim_ctx + 0x90) = 0;

    render_flush_dirty_state();

    if (*(s32 *)(ctx + 0x608) != 0) {
        gs_ot_add_copy(*(u32 *)(ctx + 0x574), *(s32 *)((u8 *)(ctx) + 0x608));
        *(s32 *)(ctx + 0x610) += *(s32 *)(ctx + 0x608);
        *(s32 *)(ctx + 0x574) = *(s32 *)(ctx + 0x570) +
                                *(s32 *)(ctx + 0x614) * 160000 +
                                (*(s32 *)(ctx + 0x610) << 4);
        *(s32 *)(ctx + 0x608) = 0;
    }

    prim_draw(6, &coords, 0, 0, 2);

    ctx = g_render_state;
    *(u8 *)(ctx + 0x2A4) = *(u8 *)(ctx + 0x2A4) & ~1;
    *(u64 *)(ctx + 0x330) |= 0x1000ULL;
    *(u8 *)(ctx + 0x364) = *(u8 *)(ctx + 0x364) & ~1;
    *(u64 *)(ctx + 0x3F0) |= 0x1000ULL;

    *(u64 *)(ctx + 0x2C0) = 0x5180BULL;
    *(u64 *)(ctx + 0x330) |= 0x2000000ULL;
    *(u64 *)(ctx + 0x380) = 0x5180BULL;
    *(u64 *)(ctx + 0x3F0) |= 0x2000000ULL;

    *(u64 *)(ctx + 0x2B0) = 1ULL;
    *(u64 *)(ctx + 0x330) |= 0x100000000ULL;
    *(u64 *)(ctx + 0x370) = 1ULL;
    *(u64 *)(ctx + 0x3F0) |= 0x100000000ULL;

    shift_val = (param_1 == 0) ? 0 : 0x700;
    val_2d0 = (u64)(shift_val >> 5) | 0x80000ULL;

    *(u64 *)(ctx + 0x2D0) = val_2d0;
    *(u64 *)(ctx + 0x330) |= 0x400000ULL;
    *(u64 *)(ctx + 0x390) = val_2d0;
    *(u64 *)(ctx + 0x3F0) |= 0x400000ULL;

    render_flush_dirty_state();

    if (*(s32 *)(ctx + 0x608) != 0) {
        gs_ot_add_copy(*(u32 *)(ctx + 0x574), *(s32 *)((u8 *)(ctx) + 0x608));
        *(s32 *)(ctx + 0x610) += *(s32 *)(ctx + 0x608);
        *(s32 *)(ctx + 0x574) = *(s32 *)(ctx + 0x570) +
                                *(s32 *)(ctx + 0x614) * 160000 +
                                (*(s32 *)(ctx + 0x610) << 4);
        *(s32 *)(ctx + 0x608) = 0;
    }
}
