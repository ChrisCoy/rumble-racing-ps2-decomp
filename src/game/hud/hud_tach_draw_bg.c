#include "ps2types.h"

extern void hud_draw_element(f32 x, f32 y, f32 scale, void *elem, f32 *rgba); /* func_001D6F30 */

/* Per-layout HUD tachometer anchor table (-0x3af8($gp)), stride 0x100. */
extern u8 D_001EDBF8[];

/*
 * hud_tach_draw_bg (@orig func_001D0B90)
 *
 * Draws the tachometer background bezel element at the layout anchor offset
 * by (x, y) with RGBA tint (0.45, 0.45, 0.45, 0.5).
 */
void hud_tach_draw_bg(void *tach, f32 x, f32 y)
{
    u8 layout_idx = *(u8 *)((u8 *)tach + 0xc46);
    u32 offset = (u32)layout_idx << 8;

    f32 *base_x = (f32 *)&D_001EDBF8[offset];
    f32 *base_y = (f32 *)&D_001EDBF8[offset + 4];
    f32 *base_scale = (f32 *)&D_001EDBF8[offset + 8];

    f32 pos_x = *base_x + x;
    f32 pos_y = *base_y + y;
    f32 scale = *base_scale;

    f32 rgba[4] __attribute__((aligned(16)));
    rgba[0] = 0.45f;
    rgba[1] = 0.45f;
    rgba[2] = 0.45f;
    rgba[3] = 0.5f;

    hud_draw_element(pos_x, pos_y, scale, tach, rgba);
}
