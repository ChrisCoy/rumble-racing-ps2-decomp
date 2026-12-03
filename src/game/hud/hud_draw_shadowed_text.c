#include "ps2types.h"
#include "engine/graphics/text.h"

/*
 * Draws a HUD text string with a drop shadow.
 *
 * `mode` (0..8, via jump table at 0x001E9600) selects horizontal/vertical alignment
 * (TEXT_FLAG_VALIGN_MIDDLE | left/right/center); modes 2,3,4,5,7 also set fixed-advance
 * width to 0.02f. The shadow is drawn in black (alpha 76.5) at (x,y) + scale*0.005,
 * then the foreground text is drawn in RGBA from D_001EEEE0[color_idx] (0..1 -> 0..255).
 *
 * ABI: ints $a0=text, $a1=mode, $a2=color_idx; floats $f12=x, $f13=y, $f14=scale.
 */

extern TextManager *g_text_manager;  /* -0x7c40($gp): font/draw context */
extern f32 D_001EEEE0[];             /* -0x2810($gp): HUD colour table, 4 floats per entry */

extern void text_set_font(u32 font_slot);              /* func_0012B370 */
extern void text_set_flags(u32 flags);                 /* func_0012B8F0 */
extern void text_set_scale_xy(f32 sx, f32 sy);         /* func_0012B880 */
extern u32 fptoui(f32 val);                            /* fptoui */
extern void text_draw(f32 x, f32 y, const char *text); /* func_0012B3A0 */

void hud_draw_shadowed_text(f32 x, f32 y, f32 scale, const char *text, u32 mode_in, u32 color_idx)
{
    u8 mode = (u8)mode_in;
    u32 style;
    f32 offset;
    f32 *color;

    switch (mode) {
    case 0:
        style = TEXT_FLAG_VALIGN_MIDDLE;
        break;
    case 8:
        style = TEXT_FLAG_VALIGN_MIDDLE | TEXT_FLAG_ALIGN_RIGHT;
        break;
    case 1:
    case 6:
        style = TEXT_FLAG_VALIGN_MIDDLE | TEXT_FLAG_ALIGN_CENTER;
        break;
    case 2:
    case 3:
    case 4:
    case 5:
    case 7:
        style = TEXT_FLAG_VALIGN_MIDDLE;
        break;
    default:
        g_text_manager->state.fixed_advance = 0;
        return;
    }

    text_set_font(0);
    text_set_flags(style);
    g_text_manager->state.fixed_advance = 0;
    if (mode >= 2 && mode != 6 && mode != 8) {
        g_text_manager->state.fixed_advance_width = 0.02f;
    }
    text_set_scale_xy(scale, scale);

    /* shadow */
    g_text_manager->state.color_index = TEXT_COLOR_DEFAULT;
    TEXT_COLOR_BYTE(g_text_manager, 0) = fptoui(0.0f);
    TEXT_COLOR_BYTE(g_text_manager, 1) = fptoui(0.0f);
    TEXT_COLOR_BYTE(g_text_manager, 2) = fptoui(0.0f);
    TEXT_COLOR_BYTE(g_text_manager, 3) = fptoui(76.5f);
    offset = 0.005f * scale;
    text_draw(x + offset, y + offset, text);

    /* foreground text in the selected colour */
    color = &D_001EEEE0[(color_idx & 0xFF) * 4];
    g_text_manager->state.color_index = TEXT_COLOR_DEFAULT;
    TEXT_COLOR_BYTE(g_text_manager, 0) = fptoui(255.0f * color[0]);
    TEXT_COLOR_BYTE(g_text_manager, 1) = fptoui(255.0f * color[1]);
    TEXT_COLOR_BYTE(g_text_manager, 2) = fptoui(255.0f * color[2]);
    TEXT_COLOR_BYTE(g_text_manager, 3) = fptoui(255.0f * color[3]);
    text_draw(x, y, text);

    g_text_manager->state.fixed_advance = 0;
}
