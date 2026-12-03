/* @orig func_001A2110 0x001A2110 */
#include "ps2types.h"

extern f32 D_001ECE00; /* UI sprite tint R */
extern f32 D_001ECE04; /* UI sprite tint G */
extern f32 D_001ECE08; /* UI sprite tint B */
extern f32 D_001ECE0C; /* UI sprite tint A */

/**
 * ui_sprite_set_color - set the RGBA float tint color used by ui_draw_sprite_quad.
 *
 * 3 callers (func_00197E60, func_001A5E20, func_001A6120).
 * @orig func_001A2110
 */
void ui_sprite_set_color(f32 r, f32 g, f32 b, f32 a)
{
    D_001ECE00 = r;
    D_001ECE04 = g;
    D_001ECE08 = b;
    D_001ECE0C = a;
}
