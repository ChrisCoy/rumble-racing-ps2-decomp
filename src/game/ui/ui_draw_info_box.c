/* @orig func_0019D4D0 0x0019D4D0 */
#include "ps2types.h"

extern void ui_set_global_alpha(f32 alpha);
extern void ui_text_select_font(s32 font_id);
extern void ui_draw_rect(s32 r, s32 g, s32 b, s32 x0, s32 y0, s32 x1, s32 y1, s32 alpha);
extern void ui_draw_frame_border(s32 r, s32 g, s32 b, s32 x0, s32 y0, s32 x1, s32 y1, s32 style);
extern void ui_text_set_shadow(f32 sx, f32 sy);
extern void ui_text_draw_wrapped(s32 r, s32 g, s32 b, s32 text, s32 x0, s32 y0, s32 x1, s32 y1, s32 align);

extern s16 *D_001F28FC;

/**
 * Draws an alpha-faded frontend info/tooltip box (background rect, border, and
 * wrapped yellow text) using the fade factor `*(s16 *)(D_001F28FC + 0xD0) / 1024.0f`.
 *
 * @orig func_0019D4D0
 */
void ui_draw_info_box(s32 width, s32 height, s32 text)
{
    f32 alpha;

    alpha = (f32)*(s16 *)((u8 *)D_001F28FC + 0xD0) / 1024.0f;
    if (width != 0 && height != 0 && text != 0) {
        s32 bg_alpha;
        ui_set_global_alpha(alpha);
        ui_text_select_font(0);
        bg_alpha = (s32)(alpha * 190.0f);
        ui_draw_rect(0xBD, 0xA2, 0x90, 0x1AD - width, 0x53, 0x1AF, height + 0x53, -(bg_alpha + 1));
        ui_draw_frame_border(0xA0, 0xA0, 0xAA, 0x1AE - width, 0x53, 0x1AE, height + 0x53, 1);
        ui_text_set_shadow(1.0f, 1.0f);
        ui_text_draw_wrapped(0xE0, 0xE0, 0x0A, text, 0x1B1 - width, 0x55, 0x1A8, height + 0x55, 1);
        ui_text_set_shadow(0.0f, 0.0f);
        ui_set_global_alpha(1.0f);
    }
}
