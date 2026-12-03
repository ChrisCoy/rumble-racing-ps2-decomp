/* @orig func_001B8B80 0x001B8B80 */
#include "ps2types.h"
#include "engine/graphics/text.h"

/* Callee declarations */
extern void RR_GsSyncPathZero(void);
extern void render_reset_cursor(void); /* func_0012DF20 */
extern void gs_ot_reset_frame(void);
extern void gs_ot_select_layer(s32);
extern void gs_ot_set_layer_offset(s32);
extern void gs_ot_set_mode(s32 a0, f32 f12);
extern void prim_set_screen(s32 a0, s32 a1, f32 f12, f32 f13); /* func_00170580 */
extern void prim_set_viewport(s32 a0, s32 a1, s32 a2, s32 a3); /* func_00170370 */
extern u8 text_get_immediate_mode(void);
extern void text_set_immediate_mode(s32 a0);
extern void text_set_aspect(f32 f12, f32 f13);

/* Global pointers resolved at link time */
extern u8 *g_render_state; /* -0x7b50($gp) */
extern u8 *g_prim_ctx; /* -0x6640($gp) */
extern u8 *D_001ED11C; /* -0x45d4($gp) */
extern TextManager *g_text_manager; /* -0x7c40($gp) */

/**
 * func_001B8B80 - Initializes display/render context, viewport parameters,
 * and sets up state registers for screen or camera configuration.
 */
void mpeg_render_begin(void) {
    u8 *ctx;
    u8 *subCtx;
    u8 *renderObj;
    u8 flag;

    RR_GsSyncPathZero();
    render_reset_cursor();
    gs_ot_reset_frame();
    gs_ot_select_layer(0);
    gs_ot_set_layer_offset(0);
    gs_ot_set_mode(1, 0.0f);

    ctx = g_render_state;
    subCtx = ctx + 0x340; /* 0x280 + 0xc0 */

    /* Setup display buffer and blend mode configuration */
    *(u64 *)(ctx + 0x2D0) = 0xFF00000001080000ULL;
    *(u64 *)(ctx + 0x330) |= 0x400000ULL;
    *(u64 *)(subCtx + 0x50) = 0xFF00000001080000ULL;
    *(u64 *)(subCtx + 0xB0) |= 0x400000ULL;

    *(u64 *)(ctx + 0x590) = 0x10ULL;
    *(u8 *)(ctx + 0x5A0) = (*(u8 *)(ctx + 0x5A0) & ~1) | 0;
    *(u64 *)(ctx + 0x600) |= 0x20000ULL;

    /* Viewport / offset adjustments */
    *(u64 *)(ctx + 0x320) = ((u64)(s32)(s16)-64.0f << 32) | 0x6C;
    *(u64 *)(ctx + 0x330) |= 0x4000ULL;

    *(u8 *)(ctx + 0x2A4) = (*(u8 *)(ctx + 0x2A4) & ~1) | 1;
    *(u64 *)(ctx + 0x330) |= 0x1000ULL;

    *(u8 *)(subCtx + 0x24) = (*(u8 *)(subCtx + 0x24) & ~1) | 1;
    *(u64 *)(subCtx + 0xB0) |= 0x1000ULL;

    *(u64 *)(ctx + 0x2C0) = 0x3180AULL;
    *(u64 *)(ctx + 0x330) |= 0x2000000ULL;
    *(u64 *)(subCtx + 0x40) = 0x3180AULL;
    *(u64 *)(subCtx + 0xB0) |= 0x2000000ULL;

    *(u64 *)(ctx + 0x2E0) = 0x720000007000ULL;
    *(u64 *)(ctx + 0x330) |= 0x800000ULL;
    *(u64 *)(subCtx + 0x60) = 0x720000007000ULL;
    *(u64 *)(subCtx + 0xB0) |= 0x800000ULL;

    /* Pack coordinate limits: x0=0, y0=511, x1=0, y1=447 -> 0x01BF000001FF0000 */
    *(u64 *)(ctx + 0x290) = 0x01BF000001FF0000ULL;
    *(u64 *)(ctx + 0x330) |= 0x400ULL;
    *(u64 *)(subCtx + 0x10) = 0x01BF000001FF0000ULL;
    *(u64 *)(subCtx + 0xB0) |= 0x400ULL;

    prim_set_screen(0x200, 0x1C0, 1.0f, 1.0f);
    prim_set_viewport(0, 0, 0x200, 0x1C0);

    renderObj = g_prim_ctx;
    *(f32 *)(renderObj + 0xC0) = 0.5f;
    *(f32 *)(renderObj + 0xC4) = 0.5f;
    *(f32 *)(renderObj + 0xC8) = 0.5f;
    *(f32 *)(renderObj + 0xCC) = 1.0f;
    *(u32 *)(renderObj + 0x90) = 0;

    flag = text_get_immediate_mode();
    *(u8 *)(D_001ED11C + 0x20) = flag;

    text_set_immediate_mode(1);
    text_set_aspect(1.0f, 1.0f);

    g_text_manager->state.color_index = 10; /* palette entry 10 */
}
