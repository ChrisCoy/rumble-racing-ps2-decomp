/* @orig func_001B8EA0 0x001B8EA0 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern void RR_GsSyncPathZero(void);
extern void render_reset_cursor(void);
extern void gs_ot_reset_frame(void);
extern void gs_ot_select_layer(s32);
extern void gs_ot_set_layer_offset(s32);
extern void gs_ot_set_mode(u8, f32);
extern void text_set_aspect(f32, f32);
extern void text_set_immediate_mode(s8);
extern void prim_set_screen(u32, u32, f32, f32);
extern void prim_set_viewport(s32, s32, s32, s32);
extern void render_flush_dirty_state(void);
extern void gs_ot_add_copy(u32, s32);
extern void gs_ot_kick(void);

/*
 * Global variables / structure pointers referenced via GP offsets
 */
struct GlobalState {
    u8 pad0[0x20];
    s8 mode;
};

struct RenderContext {
    u8 pad0[0x2a4];
    u8 flags2a4;          /* 0x2a4 */
    u8 pad2a5[0x1b];
    u64 val2c0;           /* 0x2c0 */
    u8 pad2c8[0x18];
    u64 val2e0;           /* 0x2e0 */
    u8 pad2e8[0x48];
    u64 flags330;         /* 0x330 */
    u8 pad338[0x2c];
    u8 flags364;          /* 0x364 */
    u8 pad365[0x1b];
    u64 val380;           /* 0x380 */
    u8 pad388[0x18];
    u64 val3a0;           /* 0x3a0 */
    u8 pad3a8[0x48];
    u64 flags3f0;         /* 0x3f0 */
    u8 pad3f8[0x178];
    u32 baseBuffer;       /* 0x570 */
    u32 currentBuffer;    /* 0x574 */
    u8 pad578[0x90];
    s32 pendingCount;     /* 0x608 */
    s32 pad60c;           /* 0x60c */
    s32 totalCount;       /* 0x610 */
    s32 frameIndex;       /* 0x614 */
};

extern struct GlobalState *D_001ED11C;  /* gp - 0x45d4 */
extern struct RenderContext *g_render_state;/* gp - 0x7b50 */
extern s16 D_001EF380;                  /* gp - 0x2370 */

/*
 * func_001B8EA0:
 * Configures display/rendering parameters and updates render buffers.
 */
void mpeg_render_end(void) {
    struct RenderContext *ctx;
    u64 customVal;
    s32 offset;

    RR_GsSyncPathZero();
    render_reset_cursor();
    gs_ot_reset_frame();
    gs_ot_select_layer(0);
    gs_ot_set_layer_offset(0);

    gs_ot_set_mode(1, 0.0f);
    text_set_aspect(1.0f, 0.5f);
    text_set_immediate_mode(D_001ED11C->mode);

    ctx = g_render_state;

    /* Bitfield/flag adjustments */
    ctx->flags2a4 = (ctx->flags2a4 & ~1);
    ctx->flags330 |= 0x1000ULL;
    ctx->flags364 = (ctx->flags364 & ~1);
    ctx->flags3f0 |= 0x1000ULL;

    ctx->val2c0 = 0x5180aULL;
    ctx->flags330 |= 0x2000000ULL;
    ctx->val380 = 0x5180aULL;
    ctx->flags3f0 |= 0x2000000ULL;

    offset = 0x7900 + ((D_001EF380 == 0) ? 8 : 0);
    customVal = ((u64)(u32)offset << 32) | 0x7000ULL;

    ctx->val2e0 = customVal;
    ctx->flags330 |= 0x800000ULL;
    ctx->val3a0 = customVal;
    ctx->flags3f0 |= 0x800000ULL;

    prim_set_screen(0x200, 0xe0, 1.0f, 0.5f);
    prim_set_viewport(0, 0, 0x200, 0x1c0);
    render_flush_dirty_state();

    ctx = g_render_state;
    if (ctx->pendingCount != 0) {
        gs_ot_add_copy((u32)ctx->currentBuffer, *(s32 *)((u8 *)ctx + 0x608));
        ctx->totalCount += ctx->pendingCount;
        /* (frameIndex * 160000) + ctx->baseBuffer + (totalCount * 16) */
        ctx->currentBuffer = ctx->baseBuffer + (ctx->frameIndex * 160000) + (ctx->totalCount * 16);
        ctx->pendingCount = 0;
    }

    gs_ot_kick();
    RR_GsSyncPathZero();
}
