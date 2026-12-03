/* @orig func_001AF2D0 0x001AF2D0 */
#include "ps2types.h"

extern void gfx_draw_quad_textured(f32 alpha, f32 x, f32 y, f32 w, f32 h, f32 u_scale, f32 v_scale, s32 u0, s32 v0);

/**
 * Renders the 8 border elements (4 corners and 4 edges) of a HUD pause/dialog
 * box at `(x, y)` with dimensions `(w, h)`.
 *
 * @orig func_001AF2D0
 */
void hud_draw_dialog_frame(f32 x, f32 y, f32 w, f32 h)
{
    f32 right = x + w;
    f32 bottom = y + h;

    /* Top-left corner */
    gfx_draw_quad_textured(1.0f, x - 5.0f, y - 5.0f, 12.0f, 12.0f, 0.75f, 0.6875f, 0x00, 0xc0);
    /* Top-right corner */
    gfx_draw_quad_textured(1.0f, right - 40.0f, y - 16.0f, 45.0f, 32.0f, 0.6875f, 1.0f, 0x40, 0xa0);
    /* Bottom-left corner */
    gfx_draw_quad_textured(1.0f, x - 5.0f, bottom - 14.0f, 44.0f, 32.0f, 0.671875f, 1.0f, 0x40, 0x80);
    /* Bottom-right corner */
    gfx_draw_quad_textured(1.0f, right - 7.0f, bottom - 6.0f, 12.0f, 12.0f, 0.6875f, 0.6875f, 0x20, 0xd0);
    /* Left edge */
    gfx_draw_quad_textured(1.0f, x - 5.0f, y + 6.0f, 5.0f, h - 20.0f, 0.3125f, 0.25f, 0x00, 0xd0);
    /* Top edge */
    gfx_draw_quad_textured(1.0f, x + 6.0f, y - 5.0f, w - 46.0f, 6.0f, 0.25f, 0.375f, 0x10, 0xc0);
    /* Right edge */
    gfx_draw_quad_textured(1.0f, right - 4.0f, y + 16.0f, 9.0f, h - 22.0f, 0.5625f, 0.25f, 0x20, 0xc0);
    /* Bottom edge */
    gfx_draw_quad_textured(1.0f, x + 39.0f, bottom - 2.0f, w - 46.0f, 8.0f, 0.25f, 0.5f, 0x10, 0xd0);
}
