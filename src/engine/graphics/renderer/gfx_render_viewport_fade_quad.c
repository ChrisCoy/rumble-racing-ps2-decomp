/* @orig func_001BA0C0 0x001BA0C0 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern void gs_ot_select_layer(s32);
extern void gs_ot_set_mode(u8, f32);
extern void gs_ot_add_copy(u32, s32);
extern void render_flush_dirty_state(void);
extern void prim_draw(s32, void *, s32, s32, s32);
extern void prim_set_viewport(s32, s32, s32, s32);

/*
 * External global references
 */
extern u8 *g_render_state;
/* render state: re-read on every access like the original (func_0012DF70 swaps buffers) */
#define gp_ba0 (*(u8 *volatile *)&g_render_state)
#define a3_ptr (gp_ba0 + 0x340)
extern u8 *g_prim_ctx;

/*
 * func_001BA0C0
 *
 * Configures graphic/viewport render parameters and registers,
 * sets up vertex/texture buffer parameters on stack, and updates render batches.
 */
void gfx_render_viewport_fade_quad(s32 param_1, void *param_2) {
    f32 f4, f1, f2, f0;
    f32 f20, f22, f21, f23;
    f32 stack_floats[8];
    u32 dummy_clear[4];
    u64 v0_64, v1_64, val_u64;
    u8 *gp_0b0;
    s32 cond_shift;

    f4 = *(f32 *)((u8 *)param_2 + 0x438);
    f1 = *(f32 *)((u8 *)param_2 + 0x428);
    f2 = *(f32 *)((u8 *)param_2 + 0x43c);
    f0 = *(f32 *)((u8 *)param_2 + 0x42c);

    /* 0x3b000000 = 0.001953125f (1/512.0f) */
    /* 0x3b124925 = 0.0022321429f (1/448.0f) */
    f1 = f4 + f1;
    f0 = f2 + f0;

    f20 = f4 * 0.001953125f;
    f22 = f1 * 0.001953125f;
    f21 = f2 * 0.0022321429f;
    f23 = f0 * 0.0022321429f;

    gs_ot_select_layer(1);
    gs_ot_set_mode(2, 0.0f);

    cond_shift = 0x700;
    if (param_1 == 0) {
        cond_shift = 0;
    }
    cond_shift >>= 5;


    val_u64 = ((u64)(s64)cond_shift) | 0x80000;
    v0_64 = val_u64 | 0x00ffffff00000000ULL; /* lui 0xff; ori 0xffff; dsll32 */

    *(u64 *)(gp_ba0 + 0x2d0) = v0_64;
    *(u64 *)(gp_ba0 + 0x330) |= 0x400000ULL;
    *(u64 *)(a3_ptr + 0x50) = v0_64; /* gp_ba0 + 0x390 */
    *(u64 *)(a3_ptr + 0xb0) |= 0x400000ULL; /* gp_ba0 + 0x3f0 */

    *(u8 *)(gp_ba0 + 0x2a4) = (*(u8 *)(gp_ba0 + 0x2a4) & 0xfe) | 1;
    *(u64 *)(gp_ba0 + 0x330) |= 0x1000ULL;
    *(u8 *)(a3_ptr + 0x24) = (*(u8 *)(a3_ptr + 0x24) & 0xfe) | 1; /* gp_ba0 + 0x364 */
    *(u64 *)(a3_ptr + 0xb0) |= 0x1000ULL;

    *(u64 *)(gp_ba0 + 0x2c0) = 0x3180bULL;
    *(u64 *)(gp_ba0 + 0x330) |= 0x2000000ULL;
    *(u64 *)(a3_ptr + 0x40) = 0x3180bULL; /* gp_ba0 + 0x380 */
    *(u64 *)(a3_ptr + 0xb0) |= 0x2000000ULL;

    *(u64 *)(gp_ba0 + 0x590) = 0x40ULL;
    *(u8 *)(gp_ba0 + 0x5a0) &= 0xfe;
    *(u64 *)(gp_ba0 + 0x600) |= 0x20000ULL;

    *(u64 *)(gp_ba0 + 0x280) = 0x8aULL;
    *(u64 *)(gp_ba0 + 0x330) |= 0x40000ULL;
    *(u64 *)(a3_ptr + 0x00) = 0x8aULL;
    *(u64 *)(a3_ptr + 0xb0) |= 0x40000ULL;

    stack_floats[0] = f20;
    stack_floats[1] = f21;
    *(u32 *)&stack_floats[2] = 0x3f800000;
    *(u32 *)&stack_floats[3] = 0x3f800000;
    stack_floats[4] = f22;
    stack_floats[5] = f23;
    *(u32 *)&stack_floats[6] = 0x3f800000;
    *(u32 *)&stack_floats[7] = 0x3f800000;

    prim_set_viewport(0, 0, 0x200, 0x1c0);

    dummy_clear[0] = 0;
    dummy_clear[1] = 0;
    dummy_clear[2] = 0;
    dummy_clear[3] = 0;

    gp_0b0 = (u8 *)g_prim_ctx;
    *(u32 *)(gp_0b0 + 0xc0) = 0;
    *(u32 *)(gp_0b0 + 0xc4) = 0;
    *(u32 *)(gp_0b0 + 0xc8) = 0;
    *(u32 *)(gp_0b0 + 0xcc) = 0;
    *(u32 *)(gp_0b0 + 0x90) = 0;

    render_flush_dirty_state();

    if (*(s32 *)(gp_ba0 + 0x608) != 0) {
        gs_ot_add_copy(*(s32 *)(gp_ba0 + 0x574), *(s32 *)((u8 *)(gp_ba0) + 0x608));
        *(s32 *)(gp_ba0 + 0x610) += *(s32 *)(gp_ba0 + 0x608);
        *(s32 *)(gp_ba0 + 0x574) = *(s32 *)(gp_ba0 + 0x570) +
                                   *(s32 *)(gp_ba0 + 0x614) * 160000 +
                                   (*(s32 *)(gp_ba0 + 0x610) << 4);
        *(s32 *)(gp_ba0 + 0x608) = 0;
    }

    prim_draw(6, stack_floats, 0, 0, 2);

    *(u8 *)(gp_ba0 + 0x2a4) &= 0xfe;
    *(u64 *)(gp_ba0 + 0x330) |= 0x1000ULL;
    *(u8 *)(a3_ptr + 0x24) &= 0xfe;
    *(u64 *)(a3_ptr + 0xb0) |= 0x1000ULL;

    *(u64 *)(gp_ba0 + 0x2c0) = 0x5180bULL;
    *(u64 *)(gp_ba0 + 0x330) |= 0x2000000ULL;
    *(u64 *)(a3_ptr + 0x40) = 0x5180bULL;
    *(u64 *)(a3_ptr + 0xb0) |= 0x2000000ULL;

    cond_shift = 0x700;
    if (param_1 == 0) {
        cond_shift = 0;
    }
    cond_shift >>= 5;

    v1_64 = ((u64)(s64)cond_shift) | 0x80000;
    *(u64 *)(gp_ba0 + 0x2d0) = v1_64;
    *(u64 *)(gp_ba0 + 0x330) |= 0x400000ULL;
    *(u64 *)(a3_ptr + 0x50) = v1_64;
    *(u64 *)(a3_ptr + 0xb0) |= 0x400000ULL;

    render_flush_dirty_state();

    if (*(s32 *)(gp_ba0 + 0x608) != 0) {
        gs_ot_add_copy(*(s32 *)(gp_ba0 + 0x574), *(s32 *)((u8 *)(gp_ba0) + 0x608));
        *(s32 *)(gp_ba0 + 0x610) += *(s32 *)(gp_ba0 + 0x608);
        *(s32 *)(gp_ba0 + 0x574) = *(s32 *)(gp_ba0 + 0x570) +
                                   *(s32 *)(gp_ba0 + 0x614) * 160000 +
                                   (*(s32 *)(gp_ba0 + 0x610) << 4);
        *(s32 *)(gp_ba0 + 0x608) = 0;
    }
}
