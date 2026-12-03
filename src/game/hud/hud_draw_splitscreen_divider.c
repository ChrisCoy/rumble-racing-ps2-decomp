/* @orig func_001B0B20 0x001B0B20 */
#include "ps2types.h"

extern u8 D_00000ACF;
extern u8 D_FFFFB970;
extern void prim_set_viewport(s32 x, s32 y, s32 w, s32 h);
extern void gfx_draw_quad_solid(f32 x, f32 y, f32 w, f32 h, void *color);

/**
 * Draws the horizontal split-screen divider bar (y=0.495, h=0.016 across the
 * 512x448 viewport) when split-screen mode (D_00000ACF) is active and `player_idx == 0`.
 *
 * @orig func_001B0B20
 */
void hud_draw_splitscreen_divider(s32 player_idx)
{
    if (D_00000ACF != 0 && player_idx == 0) {
        prim_set_viewport(0, 0, 0x200, 0x1C0);
        gfx_draw_quad_solid(0.0f, *(f32 *)&(u32){0x3EFD70A4}, *(f32 *)&(u32){0x3F7FBE77}, *(f32 *)&(u32){0x3C83126F}, &D_FFFFB970);
    }
}
