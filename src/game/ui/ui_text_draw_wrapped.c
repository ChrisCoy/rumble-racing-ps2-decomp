/* @orig func_001A3EE0 0x001A3EE0 */
#include "ps2types.h"
#include "engine/graphics/text.h"

/* Callee prototypes */
extern void gs_ot_select_layer(s32);
extern void gs_ot_set_mode(u8, f32);
extern void text_set_flags(s32);
extern void text_set_wrap_enabled(s32);
extern void text_set_box(f32, f32, f32, f32);
extern s32  text_measure_wrapped(u32);
extern u8   fptoui(f32);
extern f32  libm_fabsf(f32); /* func_00115D28 */
extern void text_draw(f32, f32, u32);
extern void text_flush_queued(void);

/* Globals resolved at link time */
extern s32 g_scene_mgr; /* GP - 0x6648 */
extern f32 g_ui_scale_x; /* GP - 0x5D44 */
extern f32 g_ui_scale_y; /* GP - 0x5D40 */
extern f32 g_ui_text_alpha; /* GP - 0x48F4 */
extern TextManager *g_text_manager; /* GP - 0x7C40 */
extern f32 g_ui_text_shadow_dist; /* GP + 0x1430 */
extern f32 g_ui_text_shadow_alpha; /* GP + 0x1434 */
extern f32 g_ui_text_outline; /* GP + 0x1438 */

/**
 * ui_text_draw_wrapped - draw word-wrapped UI text inside (offsetX, offsetY, width, height) with outline and shadow.
 *
 * 6 callers.
 * @orig func_001A3EE0
 */
s32 ui_text_draw_wrapped(s32 r, s32 g, s32 b, u32 tag, s32 offsetX, s32 offsetY, s32 width, s32 height, s32 alignment)
{
    f32 u;
    f32 v;
    s32 diffX;
    s32 diffY;
    s32 result;
    u8 *colorBuf;
    f32 factor;

    gs_ot_select_layer(*(s32 *)(g_scene_mgr + 0x2344) - 1);
    gs_ot_set_mode(2, 0.0f);

    if (alignment == 2) {
        text_set_flags(1);
        u = 1.0f;
        v = 0.0f;
    } else if (alignment == 1) {
        text_set_flags(2); /* a0 still 2 from 'addiu a0,zero,2' (beql delay slot not executed) */
        u = 0.5f;
        v = 0.0f;
    } else {
        text_set_flags(0); /* delay slot: a0 = 0 */
        u = 0.0f;
        v = 0.0f;
    }

    text_set_wrap_enabled(1);

    diffX = width - offsetX;
    diffY = height - offsetY;

    text_set_box(
        (f32)offsetX * 0.001953125f * g_ui_scale_x,
        (f32)offsetY * 0.0022296545f * g_ui_scale_y,
        g_ui_scale_x * ((f32)diffX * 0.001953125f),
        g_ui_scale_y * ((f32)diffY * 0.0022296545f)
    );

    result = text_measure_wrapped(tag);
    if (result == -1) {
        result = 99999;
    }

    if ((offsetX != 0 || offsetY != 0) && (g_ui_text_shadow_dist > 0.0f)) {
        factor = g_ui_text_alpha * g_ui_text_shadow_alpha;
        g_text_manager->state.color_index = TEXT_COLOR_DEFAULT;

        colorBuf = (u8 *)&g_text_manager->state.color;
        colorBuf[0] = fptoui(0.0f);
        colorBuf[1] = fptoui(0.0f);
        colorBuf[2] = fptoui(0.0f);
        colorBuf[3] = fptoui(factor * 255.0f);

        if (g_ui_text_outline > 0.0f) {
            f32 temp1 = g_ui_text_shadow_dist / libm_fabsf(g_ui_text_shadow_dist);
            f32 temp2 = g_ui_text_shadow_dist / libm_fabsf(g_ui_text_shadow_dist);
            text_draw(
                u - (1.0f / (f32)diffX) * temp1,
                v - (1.0f / (f32)diffY) * temp2,
                tag
            );
        }

        text_draw(
            u + (1.0f / (f32)diffX) * g_ui_text_shadow_dist,
            v + (1.0f / (f32)diffY) * g_ui_text_shadow_dist,
            tag
        );
    }

    g_text_manager->state.color_index = TEXT_COLOR_DEFAULT;
    colorBuf = (u8 *)&g_text_manager->state.color;
    colorBuf[0] = fptoui((f32)r * 0.0019569471f * 255.0f);
    colorBuf[1] = fptoui((f32)g * 0.0019569471f * 255.0f);
    colorBuf[2] = fptoui((f32)b * 0.0019569471f * 255.0f);
    colorBuf[3] = fptoui(g_ui_text_alpha * 255.0f);

    if (offsetX != 0 || offsetY != 0) {
        text_draw(u, v, tag);
    }

    text_set_wrap_enabled(0); /* 0x1A42A0 / 0x1A428C: a0 = 0 */

    if (offsetX != 0 || offsetY != 0) {
        text_flush_queued();
    }

    return result;
}
