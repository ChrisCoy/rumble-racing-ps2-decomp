/* @orig func_001647C0 0x001647C0 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern void gs_ot_set_layer_offset(s32); /* func_0012C1F0 */
extern void gs_ot_select_layer(s32); /* func_0012C1B0 */
extern void gs_ot_set_mode(s32 a0, f32 f12); /* func_0012C270 */
extern void render_flush_dirty_state(void); /* func_0012DF70 */
extern void gs_ot_add_copy(u32, s32); /* func_0012C340 */

/*
 * Struct for the context object pointed to by D_001E9BA0
 */
struct ContextData {
    u8 pad_000[0x2D0];
    u64 field_2D0;       /* 0x2D0 */
    u8 pad_2D8[0x08];
    u64 field_2E0;       /* 0x2E0 */
    u8 pad_2E8[0x48];
    u64 field_330;       /* 0x330 */
    u8 pad_338[0x58];
    u64 field_390;       /* 0x390 */
    u8 pad_398[0x08];
    u64 field_3A0;       /* 0x3A0 */
    u8 pad_3A8[0x48];
    u64 field_3F0;       /* 0x3F0 */
    u8 pad_3F8[0x178];
    u32 field_570;       /* 0x570 */
    u32 field_574;       /* 0x574 */
    u8 pad_578[0x90];
    s32 field_608;       /* 0x608 */
    u8 pad_60C[4];
    s32 field_610;       /* 0x610 */
    s32 field_614;       /* 0x614 */
};

/* Globals accessed via gp-relative addressing */
extern struct ContextData *g_render_state;  /* -0x7b50($gp) */
extern u32 D_001EF384;                  /* -0x236c($gp) */
extern s16 D_001EF380;                  /* -0x2370($gp) */

/*
 * func_001647C0
 *
 * Configures graphics/display register buffers in the main context structure,
 * triggers an update callback, and conditionally flushes/advances the buffer pointer.
 */
void gfx_begin_viewport_pass(void) {
    struct ContextData *ctx;
    u64 val1;
    u64 val2;
    s32 offset;

    gs_ot_set_layer_offset(0);
    gs_ot_select_layer(0);
    gs_ot_set_mode(1, 0.0f);

    ctx = g_render_state;

    offset = (D_001EF384 & 1) ? 0x700 : 0;
    val1 = ((u64)(s64)(offset >> 5)) | 0xFF00000001080000ULL;

    ctx->field_2D0 = val1;
    ctx->field_330 |= 0x400000ULL;
    ctx->field_390 = val1;
    ctx->field_3F0 |= 0x400000ULL;

    offset = 0x7900 + ((D_001EF380 == 0) ? 8 : 0);
    val2 = ((u64)(s64)offset << 32) | 0x7000ULL;

    ctx->field_2E0 = val2;
    ctx->field_330 |= 0x800000ULL;
    ctx->field_3A0 = val2;
    ctx->field_3F0 |= 0x800000ULL;

    render_flush_dirty_state();

    ctx = g_render_state;
    if (ctx->field_608 != 0) {
        gs_ot_add_copy((u32)ctx->field_574, *(s32 *)((u8 *)ctx + 0x608));
        ctx = g_render_state;
        ctx->field_610 += ctx->field_608;
        ctx->field_574 = ctx->field_570 + (ctx->field_614 * 160000) + (ctx->field_610 * 16);
        ctx = g_render_state;
        ctx->field_608 = 0;
    }
}
