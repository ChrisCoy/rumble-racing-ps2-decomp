/* @orig func_001A4310 0x001A4310 */
#include "ps2types.h"
#include "engine/graphics/text.h"

typedef struct Range {
    f32 start;
    f32 end;
} Range;

typedef struct RenderContext {
    u8 pad0[0x290];
    u64 tag0;          /* 0x290 */
    u8 pad298[0x98];
    u64 flags0;        /* 0x330 */
    u8 pad338[0x18];
    u64 tag1;          /* 0x350 */
    u8 pad358[0x98];
    u64 flags1;        /* 0x3f0 */
    u8 pad3f8[0x178];
    s32 bufBase;       /* 0x570 */
    s32 bufCurrent;    /* 0x574 */
    u8 pad578[0x90];
    s32 countDelta;    /* 0x608 */
    s32 pad60c;        /* 0x60c */
    s32 countAccum;    /* 0x610 */
    s32 strideFactor;  /* 0x614 */
} RenderContext;

typedef struct SystemState {
    s16 modeId;        /* 0x000 */
    u8 pad2[0x45f];
    u8 subMode;        /* 0x461 */
} SystemState;

typedef struct GlobalState {
    u8 pad0[0x2344];
    s32 activeIndex;   /* 0x2344 */
} GlobalState;

/* External callee prototypes */
extern void text_gradient_update_span_copy(Range *range);
extern void text_flush_queued(void);
extern f32  text_get_width(s32 arg0);
extern void text_set_gradient_mode(s32 arg0);
extern void text_set_gradient_stop(s32 arg1, f32 *vec, f32 arg0);
extern void gs_ot_select_layer(s32 arg0);
extern void gs_ot_set_mode(u8, f32);
extern void gs_ot_add_copy(u32, s32);
extern void render_flush_dirty_state(void); /* func_0012DF70 */
extern void ui_text_draw(s32 p1, s32 p2, s32 p3, s32 p4, s32 p5, s32 p6, s32 p7); /* func_001A32F0 */

/* External data references */
extern GlobalState *g_scene_mgr; /* D_001EB0A8 */
extern RenderContext *g_render_state; /* D_001E9BA0 */
extern TextManager *g_text_manager;
extern SystemState *D_001F28FC;

/*
 * func_001A4310
 *
 * Computes bounding / distance metrics using text_get_width and checks ranges.
 * If within bounds, configures graphics/packet tags on D_001E9BA0, manages buffer
 * offsets, and dispatches rendering via ui_text_draw with either direct pass-through
 * or subdivided gradient intervals.
 */
s32 ui_text_draw_clipped_scroll(s32 p1, s32 p2, s32 p3, s32 p4, s32 startIdx, s32 p6, s32 curIdx, s32 endIdx) {
    f32 span;
    f32 invScale;
    f32 step1, step2, ratio;
    f32 vec[4] __attribute__((aligned(16)));
    u64 tag;
    RenderContext *ctx;

    span = text_get_width(p4) * 512.0f;

    if (startIdx <= endIdx && (f32)curIdx <= (f32)startIdx + span) {
        gs_ot_select_layer(g_scene_mgr->activeIndex - 1);
        gs_ot_set_mode(2, 0.0f);

        ctx = g_render_state;
        tag = ((u64)(s32)(f32)curIdx) |
              (((u64)(s32)(f32)endIdx) << 16) |
              (0xE0000000000000ULL);

        ctx->tag0 = tag;
        ctx->flags0 |= 0x400;
        ctx->tag1 = tag;
        ctx->flags1 |= 0x400;
        render_flush_dirty_state();

        ctx = g_render_state;
        if (ctx->countDelta != 0) {
            gs_ot_add_copy((u32)ctx->bufCurrent, *(s32 *)((u8 *)ctx + 0x608));
            ctx->countAccum += ctx->countDelta;
            ctx->bufCurrent = ctx->bufBase +
                              ctx->strideFactor * 160000 +
                              ctx->countAccum * 16;
            ctx->countDelta = 0;
        }

        if (D_001F28FC->modeId == 0x4B0 && D_001F28FC->subMode == 2) {
            ui_text_draw(p1, p2, p3, p4, startIdx, p6, 0);
        } else {
            f32 diffEnd = (f32)(endIdx - curIdx);
            step1 = (f32)(curIdx - startIdx) / span;
            step2 = step1 + diffEnd / span;
            ratio = (32.0f / span) * (span / diffEnd);

            text_set_gradient_mode(5);
            {
                Range *rng = (Range *)&g_text_manager->state; /* gradient_start / gradient_end are its first two words */
                rng->start = step1;
                rng->end = step2;
                text_gradient_update_span_copy(rng);
            }

            invScale = 0.0019569471f;
            vec[0] = (f32)p1 * invScale;
            vec[1] = (f32)p2 * invScale;
            vec[2] = (f32)p3 * invScale;
            vec[3] = 0.0f;

            text_set_gradient_stop( 0, vec, 0.0f);

            *((u32 *)&vec[3]) = 0x3F400000;
            text_set_gradient_stop( 1, vec, ratio);

            *((u32 *)&vec[3]) = 0x3F400000;
            text_set_gradient_stop( 2, vec, 1.0f - ratio);

            vec[3] = 0.0f;
            text_set_gradient_stop( 3, vec, 1.0f);

            ui_text_draw(p1, p2, p3, p4, startIdx, p6, 0);
            text_set_gradient_mode(0);
        }

        if (D_001F28FC->modeId == 0x4B0) {
            text_flush_queued();
        }

        ctx = g_render_state;
        tag = ((u64)(s32)(f32)0.0f) |
              (((u64)(s32)(f32)512.0f) << 16) |
              (0xE0000000000000ULL);

        ctx->tag0 = tag;
        ctx->flags0 |= 0x400;
        ctx->tag1 = tag;
        ctx->flags1 |= 0x400;
        render_flush_dirty_state();

        ctx = g_render_state;
        if (ctx->countDelta != 0) {
            gs_ot_add_copy((u32)ctx->bufCurrent, *(s32 *)((u8 *)ctx + 0x608));
            ctx->countAccum += ctx->countDelta;
            ctx->bufCurrent = ctx->bufBase +
                              ctx->strideFactor * 160000 +
                              ctx->countAccum * 16;
            ctx->countDelta = 0;
        }
    }

    return (s32)span;
}
