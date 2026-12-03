/* @orig func_001B9C60 0x001B9C60 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern void gs_ot_set_layer_offset(s32);
extern void gs_ot_select_layer(s32);
extern void gs_ot_set_mode(u32 a0, f32 f12);
extern void prim_set_viewport(u32 a0, u32 a1, u32 a2, u32 a3);
extern void render_flush_dirty_state(void);
extern void gs_ot_add_copy(u32, s32);
extern void prim_draw(u32 a0, void *a1, u32 a2, u32 a3, u32 t0);

/*
 * Global variables referenced via GP
 */
extern u32 D_001EF384; /* -0x236c($gp) */
extern u8 *g_render_state; /* -0x7b50($gp) */
extern u8 *g_prim_ctx; /* -0x6640($gp) */

struct Vec4 {
    f32 x;
    f32 y;
    f32 z;
    f32 w;
};

struct RectColor {
    f32 r0, g0, b0, a0;
    f32 r1, g1, b1, a1;
};

/*
 * func_001B9C60: Sets up rendering context/parameters, clears buffers,
 * updates screen/display structures, and triggers buffer displays.
 */
void gfx_render_frame_overlay(void) {
    struct RectColor rectColor __attribute__((aligned(16)));
    struct Vec4 clearColor __attribute__((aligned(16)));
    u8 *pObj;
    u8 *pSub;
    u8 *pGp99c0;
    s32 flagVal;
    u64 v0_64;
    u64 v1_64;

    gs_ot_set_layer_offset(0);
    gs_ot_select_layer(0);
    gs_ot_set_mode(1, 0.0f);

    flagVal = 0;
    if (D_001EF384 & 1) {
        flagVal = 0x700;
    }

    v0_64 = (u64)((s64)(flagVal >> 5) | 0x80000ULL | 0x00ffffff01000000ULL);
    pObj = g_render_state;
    pSub = pObj + 0x340; /* 0x280 + 0xc0 */

    *(u64 *)(pObj + 0x2d0) = v0_64;
    *(u64 *)(pObj + 0x330) |= 0x400000ULL;
    *(u64 *)(pSub + 0x50) = v0_64;  /* offset 0x390 */
    *(u64 *)(pSub + 0xb0) |= 0x400000ULL; /* offset 0x3f0 */

    *(u8 *)(pObj + 0x2a4) = (*(u8 *)(pObj + 0x2a4) & 0xfe) | 1;
    *(u64 *)(pObj + 0x330) |= 0x1000ULL;
    *(u8 *)(pSub + 0x24) = (*(u8 *)(pSub + 0x24) & 0xfe) | 1; /* offset 0x364 */
    *(u64 *)(pSub + 0xb0) |= 0x1000ULL;

    *(u64 *)(pObj + 0x2c0) = 0x3180bULL;
    *(u64 *)(pObj + 0x330) |= 0x2000000ULL;
    *(u64 *)(pSub + 0x40) = 0x3180bULL; /* offset 0x380 */
    *(u64 *)(pSub + 0xb0) |= 0x2000000ULL;

    *(u64 *)(pObj + 0x590) = 0x40ULL;
    *(u8 *)(pObj + 0x5a0) &= 0xfe;
    *(u64 *)(pObj + 0x600) |= 0x20000ULL;

    *(u64 *)(pObj + 0x280) = 0xaaULL;
    *(u64 *)(pObj + 0x330) |= 0x40000ULL;
    *(u64 *)(pSub + 0x00) = 0xaaULL; /* offset 0x340 */
    *(u64 *)(pSub + 0xb0) |= 0x40000ULL;

    rectColor.r0 = 0.0f;
    rectColor.g0 = 0.0f;
    rectColor.b0 = 1.0f;
    rectColor.a0 = 1.0f;
    rectColor.r1 = 1.0f;
    rectColor.g1 = 1.0f;
    rectColor.b1 = 1.0f;
    rectColor.a1 = 1.0f;

    prim_set_viewport(0, 0, 0x200, 0x1c0);
    pObj = g_render_state;
    pSub = pObj + 0x340;

    clearColor.x = 0.0f;
    clearColor.y = 0.0f;
    clearColor.z = 0.0f;
    clearColor.w = 0.0f;

    pGp99c0 = g_prim_ctx;
    *(struct Vec4 *)(pGp99c0 + 0xc0) = clearColor;
    *(u32 *)(pGp99c0 + 0x90) = 0;

    render_flush_dirty_state();
    pObj = g_render_state;
    pSub = pObj + 0x340;

    if (*(s32 *)(pObj + 0x608) != 0) {
        gs_ot_add_copy(*(u32 *)(pObj + 0x574), *(s32 *)((u8 *)(pObj) + 0x608));
        *(s32 *)(pObj + 0x610) += *(s32 *)(pObj + 0x608);
        *(s32 *)(pObj + 0x574) = *(s32 *)(pObj + 0x570) +
                                *(s32 *)(pObj + 0x614) * 160000 +
                                *(s32 *)(pObj + 0x610) * 16;
        *(s32 *)(pObj + 0x608) = 0;
    }

    prim_draw(6, &rectColor, 0, 0, 2);
    pObj = g_render_state;
    pSub = pObj + 0x340;

    *(u8 *)(pObj + 0x2a4) &= 0xfe;
    *(u64 *)(pObj + 0x330) |= 0x1000ULL;
    *(u8 *)(pSub + 0x24) &= 0xfe;
    *(u64 *)(pSub + 0xb0) |= 0x1000ULL;

    *(u64 *)(pObj + 0x2c0) = 0x5180bULL;
    *(u64 *)(pObj + 0x330) |= 0x2000000ULL;
    *(u64 *)(pSub + 0x40) = 0x5180bULL;
    *(u64 *)(pSub + 0xb0) |= 0x2000000ULL;

    flagVal = 0;
    if (D_001EF384 & 1) {
        flagVal = 0x700;
    }

    v1_64 = (u64)((s64)(flagVal >> 5) | 0x80000ULL | 0xff00000001000000ULL);

    *(u64 *)(pObj + 0x2d0) = v1_64;
    *(u64 *)(pObj + 0x330) |= 0x400000ULL;
    *(u64 *)(pSub + 0x50) = v1_64;
    *(u64 *)(pSub + 0xb0) |= 0x400000ULL;

    render_flush_dirty_state();
    pObj = g_render_state;
    pSub = pObj + 0x340;

    if (*(s32 *)(pObj + 0x608) != 0) {
        gs_ot_add_copy(*(u32 *)(pObj + 0x574), *(s32 *)((u8 *)(pObj) + 0x608));
        *(s32 *)(pObj + 0x610) += *(s32 *)(pObj + 0x608);
        *(s32 *)(pObj + 0x574) = *(s32 *)(pObj + 0x570) +
                                *(s32 *)(pObj + 0x614) * 160000 +
                                *(s32 *)(pObj + 0x610) * 16;
        *(s32 *)(pObj + 0x608) = 0;
    }
}
