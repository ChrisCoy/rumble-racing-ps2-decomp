/* @orig func_001A32F0 0x001A32F0 */
#include "ps2types.h"
#include "engine/graphics/text.h"

/* Callee declarations */
extern f32 libm_fabsf(f32); /* func_00115D28 */
extern u8 fptoui(f32); /* func_001200A8 */
extern s64 text_locate_char(s32, void *, u32, s32, s8, f32 *, s32, f32 *, f32 *); /* func_00129EE0 */
extern void text_draw(f32, f32, u32); /* func_0012B3A0 */
extern void text_flush_queued(void); /* func_0012B700 */
extern f32 text_get_width(u32 str); /* func_0012B890 */
extern void text_set_flags(s32); /* func_0012B8F0 */
extern void gs_ot_select_layer(s32); /* func_0012C1B0 */
extern void gs_ot_set_mode(u8 flag, f32 value); /* func_0012C270 */
extern void ui_draw_sprite_quad(f32, f32, f32, f32, f32, s32); /* func_001A0F20 */

/* Global variables and pointers */
extern TextManager *g_text_manager; /* D_001E9AB0 */
extern u8 *g_scene_mgr; /* D_001EB0A8 */
extern f32 g_ui_scale_x; /* D_001EB9AC */
extern f32 g_ui_scale_y; /* D_001EB9B0 */
extern u8 g_ui_text_icons_enabled; /* D_001ECC31 */
extern u8 g_ui_text_icon_slots[]; /* D_001ECC40 */
extern f32 g_ui_text_alpha; /* D_001ECDFC */
extern s16 *D_001F28FC;
extern f32 g_ui_text_shadow_dist; /* D_001F2B20 */
extern f32 g_ui_text_shadow_alpha; /* D_001F2B24 */
extern f32 g_ui_text_outline; /* D_001F2B28 */

/**
 * ui_text_draw - draw UI / HUD text at pixel position (pos_x, pos_y) of the 512 x 448 screen with the stock UI look.
 * r, g, b are 0..255 (scaled to the GS 0..0x80 range: x * 255 / 511), the alpha is g_ui_text_alpha.
 *   align_mode: 2 = right-aligned at pos_x, 1 = centred on it, anything else = left (maps to text_set_flags 1 / 2 / 0).
 * Order: select the last viewport's layer in tail mode (gs_ot_set_mode 2), then outline when g_ui_text_outline > 0
 * (3 rings at distances 3 / 4.5 / 6 px, six offset copies each, a fixed dark-brown colour fading outwards), black drop shadow
 * when g_ui_text_shadow_dist > 0 (one copy at +d / +d, alpha g_ui_text_alpha * g_ui_text_shadow_alpha, plus a 1-pixel
 * up-left copy when an outline is on), then the text in its own colour. Positions are (x / 512) * g_ui_scale_x and
 * (y / 448) * g_ui_scale_y. The queue is flushed (text_flush_queued) unless D_001F28FC is non-NULL and its first halfword
 * is 0x4B0.
 * With g_ui_text_icons_enabled each of the 10 icon slots whose marker character occurs in the text gets a sprite drawn at
 * that character's position (text_locate_char) via func_001A0F20. Returns the text width in pixels.
 * 23 callers (ui_text_draw_int and menus / HUD).
 * @orig func_001A32F0
 */
s32 ui_text_draw(s32 r, s32 g, s32 b, u32 text, s32 posX, s32 posY, s32 alignMode) {
    f32 colorArray[4];
    f32 shadowOffset;
    f32 alpha;
    f32 charWidth;
    s32 i;

    gs_ot_select_layer(*(s32 *)(g_scene_mgr + 0x2344) - 1);
    gs_ot_set_mode(2, 0.0f);

    colorArray[0] = (f32)r * 0.0019569471f;
    colorArray[1] = (f32)g * 0.0019569471f;
    colorArray[2] = (f32)b * 0.0019569471f;
    colorArray[3] = g_ui_text_alpha;

    g_text_manager->state.color_index = TEXT_COLOR_DEFAULT;
    TEXT_COLOR_BYTE(g_text_manager, 0) = fptoui(colorArray[0] * 255.0f);
    TEXT_COLOR_BYTE(g_text_manager, 1) = fptoui(colorArray[1] * 255.0f);
    TEXT_COLOR_BYTE(g_text_manager, 2) = fptoui(colorArray[2] * 255.0f);
    TEXT_COLOR_BYTE(g_text_manager, 3) = fptoui(colorArray[3] * 255.0f);

    if (alignMode == 2) {
        text_set_flags(TEXT_FLAG_ALIGN_RIGHT);
    } else if (alignMode == 1) {
        text_set_flags(TEXT_FLAG_ALIGN_CENTER);
    } else {
        text_set_flags(0);
    }

    if (g_ui_text_outline > 0.0f) {
        for (i = 2; i < 5; i++) {
            shadowOffset = (f32)i * 1.5f;
            alpha = g_ui_text_alpha * ((f32)(6 - i) * 0.024f) * g_ui_text_outline;

            *(u32 *)&colorArray[0] = 0x3E824120;
            *(u32 *)&colorArray[1] = 0x3E345A2D;
            *(u32 *)&colorArray[2] = 0x3D406030;
            colorArray[3] = alpha;

            g_text_manager->state.color_index = TEXT_COLOR_DEFAULT;
            TEXT_COLOR_BYTE(g_text_manager, 0) = fptoui(colorArray[0] * 255.0f);
            TEXT_COLOR_BYTE(g_text_manager, 1) = fptoui(colorArray[1] * 255.0f);
            TEXT_COLOR_BYTE(g_text_manager, 2) = fptoui(colorArray[2] * 255.0f);
            TEXT_COLOR_BYTE(g_text_manager, 3) = fptoui(colorArray[3] * 255.0f);

            text_draw((((f32)posX - shadowOffset) * 0.001953125f) * g_ui_scale_x,
                          (((f32)posY - shadowOffset) * 0.0022296545f) * g_ui_scale_y,
                          text);
            text_draw((((f32)posX + shadowOffset) * 0.001953125f) * g_ui_scale_x,
                          (((f32)posY - shadowOffset) * 0.0022296545f) * g_ui_scale_y,
                          text);
            text_draw((((f32)posX - shadowOffset) * 0.001953125f) * g_ui_scale_x,
                          (((f32)posY + shadowOffset) * 0.0022296545f) * g_ui_scale_y,
                          text);
            text_draw((((f32)posX + shadowOffset) * 0.001953125f) * g_ui_scale_x,
                          (((f32)posY + shadowOffset) * 0.0022296545f) * g_ui_scale_y,
                          text);
            text_draw((((f32)posX - shadowOffset) * 0.001953125f) * g_ui_scale_x,
                          ((f32)posY * 0.0022296545f) * g_ui_scale_y,
                          text);
            text_draw((((f32)posX + shadowOffset) * 0.001953125f) * g_ui_scale_x,
                          ((f32)posY * 0.0022296545f) * g_ui_scale_y,
                          text);
        }
    }

    if (g_ui_text_shadow_dist > 0.0f) {
        colorArray[0] = 0.0f;
        colorArray[1] = 0.0f;
        colorArray[2] = 0.0f;
        colorArray[3] = g_ui_text_alpha * g_ui_text_shadow_alpha;

        g_text_manager->state.color_index = TEXT_COLOR_DEFAULT;
        TEXT_COLOR_BYTE(g_text_manager, 0) = fptoui(colorArray[0] * 255.0f);
        TEXT_COLOR_BYTE(g_text_manager, 1) = fptoui(colorArray[1] * 255.0f);
        TEXT_COLOR_BYTE(g_text_manager, 2) = fptoui(colorArray[2] * 255.0f);
        TEXT_COLOR_BYTE(g_text_manager, 3) = fptoui(colorArray[3] * 255.0f);

        if (g_ui_text_outline > 0.0f) {
            f32 dist1 = libm_fabsf(g_ui_text_shadow_dist);
            f32 offX = (((f32)posX - (g_ui_text_shadow_dist / dist1)) * 0.001953125f) * g_ui_scale_x;
            f32 dist2 = libm_fabsf(g_ui_text_shadow_dist);
            text_draw(offX,
                          (((f32)posY - (g_ui_text_shadow_dist / dist2)) * 0.0022296545f) * g_ui_scale_y,
                          text);
        }

        text_draw((((f32)posX + g_ui_text_shadow_dist) * 0.001953125f) * g_ui_scale_x,
                      (((f32)posY + g_ui_text_shadow_dist) * 0.0022296545f) * g_ui_scale_y,
                      text);
    }

    colorArray[0] = (f32)r * 0.0019569471f;
    colorArray[1] = (f32)g * 0.0019569471f;
    colorArray[2] = (f32)b * 0.0019569471f;
    colorArray[3] = g_ui_text_alpha;

    g_text_manager->state.color_index = TEXT_COLOR_DEFAULT;
    TEXT_COLOR_BYTE(g_text_manager, 0) = fptoui(colorArray[0] * 255.0f);
    TEXT_COLOR_BYTE(g_text_manager, 1) = fptoui(colorArray[1] * 255.0f);
    TEXT_COLOR_BYTE(g_text_manager, 2) = fptoui(colorArray[2] * 255.0f);
    TEXT_COLOR_BYTE(g_text_manager, 3) = fptoui(colorArray[3] * 255.0f);

    text_draw(((f32)posX * 0.001953125f) * g_ui_scale_x,
                  ((f32)posY * 0.0022296545f) * g_ui_scale_y,
                  text);

    if (D_001F28FC == (s16 *)0 || *D_001F28FC != 0x4B0) {
        text_flush_queued();
    }

    charWidth = text_get_width(text);
    s32 totalWidth = (s32)(charWidth * 512.0f);

    if (g_ui_text_icons_enabled != 0) {
        f32 basePosX = (f32)totalWidth;
        f32 curX = (f32)posX;
        f32 curY = (f32)posY;

        if (alignMode == 1) {
            curX = curX - (basePosX * 0.5f);
        }

        for (i = 0; i < 10; i++) {
            f32 glyphMetrics[3];
            s32 fontIdx = g_text_manager->state.font_slot;
            s32 fontPtr = *(s32 *)((u8 *)g_text_manager + (fontIdx * 4) + TEXT_FONTS_OFFSET);
            s8 glyphChar = *(s8 *)(g_ui_text_icon_slots + 0x28 + (i * 0x2C));

            s64 status = text_locate_char(fontPtr,
                                       (u8 *)&g_text_manager->state,
                                       text,
                                       0,
                                       glyphChar,
                                       &glyphMetrics[0],
                                       0,
                                       &glyphMetrics[1],
                                       &glyphMetrics[2]);

            if (status != -1) {
                u8 *entry = g_ui_text_icon_slots + (i * 0x2C);
                f32 x1 = curX + ((glyphMetrics[0] + glyphMetrics[1]) * 512.0f);
                f32 y1 = curY + (glyphMetrics[2] * 448.0f);
                f32 offX = *(f32 *)(entry + 0x20);
                f32 offY = *(f32 *)(entry + 0x24);
                f32 sizeW = (f32)*(s32 *)(entry + 0x18);
                f32 sizeH = (f32)*(s32 *)(entry + 0x1C);
                s32 flags = *(s32 *)(entry + 0xC);

                ui_draw_sprite_quad(x1 + offX,
                              y1 + offY,
                              (x1 + sizeW) + offX,
                              (y1 + sizeH) + offY,
                              0.0f,
                              flags);
            }
        }
    }

    return (s32)(f32)(s32)(charWidth * 512.0f);
}
