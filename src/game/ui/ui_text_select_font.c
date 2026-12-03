/* @orig func_001A4C50 0x001A4C50 */
#include "ps2types.h"

extern void text_set_font(s32 mode); /* func_0012B370 */
extern void text_set_advance_scale(f32 scale); /* func_0012B870 */
extern void text_set_scale_xy(f32 sx, f32 sy); /* func_0012B880 */

/* g_ui_scale_y (g_ui_scale_y) read through its $gp slot, as the original does */
#define UI_SCALE_Y GPF32(-0x5D40)

/**
 * ui_text_select_font - choose the text font for UI drawing and give it its stock scaling: fonts 0 and 4 get an advance
 * scale of 1.1 (slightly looser), every other font 1.0; the x scale is 1.0 and the y scale follows g_ui_scale_y.
 * 22 callers (menus / HUD) call it before ui_text_draw.
 * @orig func_001A4C50
 */
void ui_text_select_font(s32 font) {
    text_set_font(font);
    if (font == 4 || font == 0) {
        text_set_advance_scale(1.1f);
        text_set_scale_xy(1.0f, UI_SCALE_Y);
    } else {
        text_set_advance_scale(1.0f);
        text_set_scale_xy(1.0f, UI_SCALE_Y);
    }
}
