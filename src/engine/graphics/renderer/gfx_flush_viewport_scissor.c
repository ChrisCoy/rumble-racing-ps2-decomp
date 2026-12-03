/* @orig func_001BAA00 0x001BAA00 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern void gs_ot_select_layer(s32 arg0); /* func_0012C1B0 */
extern void gs_ot_set_layer_offset(s32); /* func_0012C1F0 */
extern void gs_ot_set_mode(s32 arg0, f32 arg1); /* func_0012C270 */
extern void gs_ot_add_copy(u32, s32); /* func_0012C340 */
extern void render_flush_dirty_state(void); /* func_0012DF70 */

/*
 * Global structure accessed via GP-relative pointer at -0x7b50($gp)
 */
struct ContextData {
    u8 pad0[0x2b0];
    u64 field_2b0;
    u8 pad2b8[0x18];
    u64 field_2d0;
    u8 pad2d8[0x58];
    u64 field_330;
    u8 pad338[0x38];
    u64 field_370;
    u8 pad378[0x18];
    u64 field_390;
    u8 pad398[0x58];
    u64 field_3f0;
    u8 pad3f8[0x178];
    u32 field_570;
    u32 field_574;
    u8 pad578[0x90];
    u32 field_608;
    u8 pad_60C[4];
    u32 field_610;
    u32 field_614;
};

#define D_001BAA00_gp ((struct ContextData *)GP32(-0x7B50))

/*
 * func_001BAA00:
 * Configures display/rendering context registers, conditionally flushes/updates
 * buffer state, and adjusts buffer offsets based on active counts and dimensions.
 */
void gfx_flush_viewport_scissor(s32 param_1, s32 param_2) {
    struct ContextData *ctx;
    u64 val;
    s32 shiftVal;

    if (param_2 == 0) {
        gs_ot_set_layer_offset(0);
        gs_ot_select_layer(1);
    } else {
        gs_ot_select_layer(1);
    }

    gs_ot_set_mode(2, 0.0f);

    shiftVal = (param_1 != 0) ? (0x700 >> 5) : 0;
    val = (u64)(u32)shiftVal | 0xFF00000001080000ULL;

    ctx = D_001BAA00_gp;

    ctx->field_2d0 = val;
    ctx->field_330 |= 0x400000ULL;
    ctx->field_390 = val;
    ctx->field_3f0 |= 0x400000ULL;

    ctx->field_2b0 = 0;
    ctx->field_330 |= 0x100000000ULL;
    ctx->field_370 = 0;
    ctx->field_3f0 |= 0x100000000ULL;

    render_flush_dirty_state();

    ctx = D_001BAA00_gp;
    if (ctx->field_608 != 0) {
        gs_ot_add_copy((u32)ctx->field_574, *(s32 *)((u8 *)ctx + 0x608));

        ctx = D_001BAA00_gp;
        ctx->field_610 += ctx->field_608;
        ctx->field_574 = ctx->field_570 + (ctx->field_614 * 160000) + (ctx->field_610 * 16);
        ctx->field_608 = 0;
    }
}
