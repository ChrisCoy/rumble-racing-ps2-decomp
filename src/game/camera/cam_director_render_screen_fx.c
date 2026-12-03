/* @orig func_001BAB50 0x001BAB50 */
#include "ps2types.h"

// Forward declarations of callees
extern s32 math_rand_next_a(void); /* func_00127ED0 */
extern void gs_ot_select_layer(s32 arg0); /* func_0012C1B0 */
extern void gs_ot_set_layer_offset(s32); /* func_0012C1F0 */
extern void gs_ot_set_mode(u8, f32); /* func_0012C270 */
extern void gs_ot_add_copy(u32, s32); /* func_0012C340 */
extern void render_flush_dirty_state(void); /* func_0012DF70 */
extern void prim_draw(s32 arg0, void *arg1, s32 arg2, void *arg3, s32 arg4); /* func_0016FD80 */
extern void prim_set_viewport(s32 arg0, s32 arg1, s32 arg2, s32 arg3); /* func_00170370 */

// External global structures and pointers
extern u8 *g_scene_mgr; /* D_001EB0A8 */
extern u8 g_render_state[]; /* D_001E9BA0 */
extern u8 g_prim_ctx[]; /* D_001EB0B0 */

/*
 * func_001BAB50
 *
 * Configures graphic context / display list parameters, sets up quad/vertex coordinates
 * with randomized offsets, submits primitives and updates buffers.
 */
void cam_director_render_screen_fx(f32 param_1, f32 param_2, s32 param_3, s32 param_4) {
    f32 f20, f21, f22, f23, f24, f25;
    u8 *gp_84b0;
    u8 *gp_99c0;
    u8 *s1 = NULL; /* original leaves caller's $s1 when param_4 == 0 */
    u64 val64;
    u32 lz1, lz2;
    s32 flag;
    u32 rand_val;
    f32 r1, r2;
    f32 vtx2[8] __attribute__((aligned(16)));
    f32 vtx_buf[8] __attribute__((aligned(16)));
    f32 color_buf[4] __attribute__((aligned(16)));
    union { u32 u; f32 f; } bits;

    f22 = param_1;
    f21 = param_2;

    if (param_4 != 0) {
        s1 = *(u8 **)(*(u8 **)(g_scene_mgr + 4));
        f20 = *(f32 *)(s1 + 0x438) * 0.001953125f; // 0x3b000000
        f24 = (*(f32 *)(s1 + 0x438) + *(f32 *)(s1 + 0x428)) * 0.001953125f;
        f23 = *(f32 *)(s1 + 0x43c) * 0.0022321429f; // 0x3b124925
        f25 = (*(f32 *)(s1 + 0x43c) + *(f32 *)(s1 + 0x42c)) * 0.0022321429f;
        gs_ot_select_layer(1);
    } else {
        f20 = 0.0f;
        f24 = 1.0f;
        f23 = 0.0f;
        gs_ot_set_layer_offset(0);
        f25 = 1.0f;
        gs_ot_select_layer(1);
    }

    gs_ot_set_mode(2, 0.0f);

    gp_84b0 = *(u8 **)g_render_state;

    *(u8 *)(gp_84b0 + 0x2A4) = (*(u8 *)(gp_84b0 + 0x2A4) & 0xFE) | 1;
    *(u64 *)(gp_84b0 + 0x330) |= 0x1000;
    *(u8 *)(gp_84b0 + 0x364) = (*(u8 *)(gp_84b0 + 0x364) & 0xFE) | 1;
    *(u64 *)(gp_84b0 + 0x3F0) |= 0x1000;

    *(u64 *)(gp_84b0 + 0x590) = 0x50;
    *(u8 *)(gp_84b0 + 0x5A0) &= 0xFE;
    *(u64 *)(gp_84b0 + 0x600) |= 0x20000;

    val64 = ((u64)(s64)(s32)(f22 * 255.0f) << 32) | 0x64;
    *(u64 *)(gp_84b0 + 0x280) = val64;
    *(u64 *)(gp_84b0 + 0x330) |= 0x40000;
    *(u64 *)(gp_84b0 + 0x340) = val64;
    *(u64 *)(gp_84b0 + 0x3F0) |= 0x40000;

    *(u64 *)(gp_84b0 + 0x2C0) = 0x34805;
    *(u64 *)(gp_84b0 + 0x330) |= 0x2000000;
    *(u64 *)(gp_84b0 + 0x380) = 0x34805;
    *(u64 *)(gp_84b0 + 0x3F0) |= 0x2000000;

    *(u64 *)(gp_84b0 + 0x2F0) = 5;
    *(u64 *)(gp_84b0 + 0x330) |= 0x1000000;
    *(u64 *)(gp_84b0 + 0x3B0) = 5;
    *(u64 *)(gp_84b0 + 0x3F0) |= 0x1000000;

    val64 = ((u64)(s64)(s32)(*(f32 *)(s1 + 0x5B8) * 16.0f) << 32) |
            ((u64)*(s32 *)(s1 + 0x5B4) << 19) | 0x6C;
    *(u64 *)(gp_84b0 + 0x320) = val64;
    *(u64 *)(gp_84b0 + 0x330) |= 0x4000;

    lz1 = 0x1E - __builtin_clz(0x200);
    if ((1U << lz1) != 0x200) {
        lz1++;
    }
    lz2 = 0x1E - __builtin_clz(0x100);
    if ((1U << lz2) != 0x100) {
        lz2++;
    }

    flag = (param_3 != 0) ? 0 : 0x700;

    val64 = ((u64)0x20000004 << 32) |
            ((u64)(s64)(s32)lz2 << 30) |
            ((u64)(s64)(s32)lz1 << 26) |
            ((u64)(s64)(s32)8 << 14) |
            (u64)(s64)flag;

    *(u64 *)(gp_84b0 + 0x310) = val64;
    *(u32 *)(gp_84b0 + 0x338) = 4;
    *(u64 *)(gp_84b0 + 0x330) |= 0x10000;

    *(u64 *)(gp_84b0 + 0x3D0) = val64;
    *(u32 *)(gp_84b0 + 0x3F8) = 4;
    *(u64 *)(gp_84b0 + 0x3F0) |= 0x10000;

    flag = (param_3 == 0) ? 0 : 0x700;
    val64 = 0xFF00000000000000ULL | ((u64)8 << 16) | (u64)(s64)(flag >> 5);
    *(u64 *)(gp_84b0 + 0x2D0) = val64;
    *(u64 *)(gp_84b0 + 0x330) |= 0x400000;
    *(u64 *)(gp_84b0 + 0x390) = val64;
    *(u64 *)(gp_84b0 + 0x3F0) |= 0x400000;

    /* Quad vertices at sp+0x50: {u0,v0,1,1, u1,v1,1,1} */
    vtx2[0] = f20;
    vtx2[1] = f23;
    *(u32 *)&vtx2[2] = 0x3F800000;
    *(u32 *)&vtx2[3] = 0x3F800000;
    vtx2[4] = f24;
    vtx2[5] = f25;
    *(u32 *)&vtx2[6] = 0x3F800000;
    *(u32 *)&vtx2[7] = 0x3F800000;

    /* UV block at sp+0x70: only x/y of each entry written (rest left as-is, like the original) */
    vtx_buf[0] = vtx2[0];
    vtx_buf[1] = vtx2[1];
    vtx_buf[4] = vtx2[4];
    vtx_buf[5] = vtx2[5];
    vtx_buf[1] = vtx_buf[1] * 0.875f;
    vtx_buf[5] = vtx_buf[5] * 0.875f;

    /* Random jitter: build a float in [1,2) from 23 random mantissa bits */
    rand_val = math_rand_next_a();
    bits.u = (rand_val & 0x7FFFFF) | 0x3F800000;
    r1 = f21 * ((bits.f - 1.0f) - 0.5f);

    rand_val = math_rand_next_a();
    bits.u = (rand_val & 0x7FFFFF) | 0x3F800000;
    r2 = f21 * ((bits.f - 1.0f) - 0.5f);

    vtx2[0] += r1;
    vtx2[1] += r2;
    vtx2[4] += r1;
    vtx2[5] += r2;

    prim_set_viewport(0, 0, 0x200, 0x1C0);

    color_buf[0] = 0.5f;
    color_buf[1] = 0.5f;
    color_buf[2] = 0.5f;
    color_buf[3] = 1.0f;

    gp_99c0 = *(u8 **)g_prim_ctx;
    *(f32 *)(gp_99c0 + 0xC0) = 0.5f;
    *(f32 *)(gp_99c0 + 0xC4) = 0.5f;
    *(f32 *)(gp_99c0 + 0xC8) = 0.5f;
    *(f32 *)(gp_99c0 + 0xCC) = 1.0f;
    *(u32 *)(gp_99c0 + 0x90) = 0;

    render_flush_dirty_state();

    if (*(s32 *)(gp_84b0 + 0x608) != 0) {
        gs_ot_add_copy(*(s32 *)(gp_84b0 + 0x574), *(s32 *)((u8 *)(gp_84b0) + 0x608));
        *(s32 *)(gp_84b0 + 0x610) += *(s32 *)(gp_84b0 + 0x608);
        *(s32 *)(gp_84b0 + 0x574) = *(s32 *)(gp_84b0 + 0x570) +
                                    (*(s32 *)(gp_84b0 + 0x614) * 160000) +
                                    (*(s32 *)(gp_84b0 + 0x610) * 16);
        *(s32 *)(gp_84b0 + 0x608) = 0;
    }

    prim_draw(6, vtx2, 0, vtx_buf, 2);

    flag = (param_3 == 0) ? 0 : 0x700;
    val64 = 0xFF00000001000000ULL | ((u64)8 << 16) | (u64)(s64)(flag >> 5);
    *(u64 *)(gp_84b0 + 0x2D0) = val64;
    *(u64 *)(gp_84b0 + 0x330) |= 0x400000;
    *(u64 *)(gp_84b0 + 0x390) = val64;
    *(u64 *)(gp_84b0 + 0x3F0) |= 0x400000;

    *(u8 *)(gp_84b0 + 0x2A4) &= 0xFE;
    *(u64 *)(gp_84b0 + 0x330) |= 0x1000;
    *(u8 *)(gp_84b0 + 0x364) &= 0xFE;
    *(u64 *)(gp_84b0 + 0x3F0) |= 0x1000;

    *(u64 *)(gp_84b0 + 0x2C0) = 0x5180B;
    *(u64 *)(gp_84b0 + 0x330) |= 0x2000000;
    *(u64 *)(gp_84b0 + 0x380) = 0x5180B;
    *(u64 *)(gp_84b0 + 0x3F0) |= 0x2000000;

    render_flush_dirty_state();

    if (*(s32 *)(gp_84b0 + 0x608) != 0) {
        gs_ot_add_copy(*(s32 *)(gp_84b0 + 0x574), *(s32 *)((u8 *)(gp_84b0) + 0x608));
        *(s32 *)(gp_84b0 + 0x610) += *(s32 *)(gp_84b0 + 0x608);
        *(s32 *)(gp_84b0 + 0x574) = *(s32 *)(gp_84b0 + 0x570) +
                                    (*(s32 *)(gp_84b0 + 0x614) * 160000) +
                                    (*(s32 *)(gp_84b0 + 0x610) * 16);
        *(s32 *)(gp_84b0 + 0x608) = 0;
    }
}
