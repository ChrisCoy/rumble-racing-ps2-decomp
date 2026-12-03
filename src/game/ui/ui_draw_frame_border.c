/* @orig func_001A2C50 0x001A2C50 */
#include "ps2types.h"

extern void ui_draw_sprite_quad(f32 x0, f32 y0, f32 x1, f32 y1, f32 z, s32 sprite_id); /* func_001A0F20 */

/**
 * ui_draw_frame_border - draw an 8-piece (4 corners + 4 edges) UI frame border in style 0, 1, or 2.
 *
 * $a0-$a2 (r, g, b) are unused; bounds are (x0, y0, x1, y1) and `style` selects the sprite set.
 * 13 callers.
 * @orig func_001A2C50
 */
void ui_draw_frame_border(s32 unused_r, s32 unused_g, s32 unused_b, s32 x0, s32 y0, s32 x1, s32 y1, s32 style)
{
    if (style == 2) {
        ui_draw_sprite_quad((f32)(x0 - 4), (f32)(y0 - 4), (f32)(x0 + 1), (f32)(y0 + 1), 0.0f, 0x13);
        ui_draw_sprite_quad((f32)(x1 + 2), (f32)(y0 + 2), (f32)(x1 - 14), (f32)(y0 - 7), 0.0f, 0x14);
        ui_draw_sprite_quad((f32)(x0 - 3), (f32)(y1 - 3), (f32)(x0 + 13), (f32)(y1 + 6), 0.0f, 0x14);
        ui_draw_sprite_quad((f32)(x1 + 3), (f32)(y1 + 3), (f32)(x1 - 2), (f32)(y1 - 2), 0.0f, 0x13);
        ui_draw_sprite_quad((f32)x0, (f32)(y0 - 4), (f32)(x1 - 13), (f32)y0, 0.0f, 0x16);
        ui_draw_sprite_quad((f32)(x0 + 12), (f32)(y1 + 3), (f32)(x1 - 1), (f32)(y1 - 1), 0.0f, 0x16);
        ui_draw_sprite_quad((f32)(x0 - 4), (f32)y0, (f32)x0, (f32)(y1 - 2), 0.0f, 0x15);
        ui_draw_sprite_quad((f32)(x1 + 3), (f32)(y0 + 1), (f32)(x1 - 1), (f32)(y1 - 1), 0.0f, 0x15);
    } else if (style == 1) {
        ui_draw_sprite_quad((f32)(x0 - 6), (f32)(y0 - 5), (f32)x0, (f32)(y0 + 1), 0.0f, 0x0B);
        ui_draw_sprite_quad((f32)(x1 - 35), (f32)(y0 - 16), (f32)(x1 + 10), (f32)(y0 + 16), 0.0f, 0x0E);
        ui_draw_sprite_quad((f32)(x0 - 6), (f32)(y1 - 13), (f32)(x0 + 38), (f32)(y1 + 19), 0.0f, 0x0D);
        ui_draw_sprite_quad((f32)(x1 - 2), (f32)(y1 - 4), (f32)(x1 + 10), (f32)(y1 + 8), 0.0f, 0x0C);
        ui_draw_sprite_quad((f32)x0, (f32)(y0 - 5), (f32)(x1 - 35), (f32)(y0 + 1), 0.0f, 0x0F);
        ui_draw_sprite_quad((f32)(x0 + 38), (f32)(y1 - 1), (f32)(x1 - 2), (f32)(y1 + 8), 0.0f, 0x11);
        ui_draw_sprite_quad((f32)(x0 - 6), (f32)(y0 + 1), (f32)x0, (f32)(y1 - 13), 0.0f, 0x10);
        ui_draw_sprite_quad((f32)x1, (f32)(y0 + 16), (f32)(x1 + 10), (f32)(y1 - 4), 0.0f, 0x12);
    } else {
        ui_draw_sprite_quad((f32)x0, (f32)(y0 - 4), (f32)(x1 - 1), (f32)y0, 0.0f, 0x16);
        ui_draw_sprite_quad((f32)x0, (f32)(y1 + 3), (f32)(x1 - 1), (f32)(y1 - 1), 0.0f, 0x16);
        ui_draw_sprite_quad((f32)(x0 - 4), (f32)y0, (f32)x0, (f32)(y1 - 1), 0.0f, 0x15);
        ui_draw_sprite_quad((f32)(x1 + 3), (f32)y0, (f32)(x1 - 1), (f32)(y1 - 1), 0.0f, 0x15);
        ui_draw_sprite_quad((f32)(x0 - 4), (f32)(y0 - 4), (f32)(x0 + 1), (f32)(y0 + 1), 0.0f, 0x13);
        ui_draw_sprite_quad((f32)(x1 + 3), (f32)(y0 - 4), (f32)(x1 - 2), (f32)(y0 + 1), 0.0f, 0x13);
        ui_draw_sprite_quad((f32)(x0 - 4), (f32)(y1 + 3), (f32)(x0 + 1), (f32)(y1 - 2), 0.0f, 0x13);
        ui_draw_sprite_quad((f32)(x1 + 3), (f32)(y1 + 3), (f32)(x1 - 2), (f32)(y1 - 2), 0.0f, 0x13);
    }
}
