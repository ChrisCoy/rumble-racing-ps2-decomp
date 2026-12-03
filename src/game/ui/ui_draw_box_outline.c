/* @orig func_001A1BE0 0x001A1BE0 */
#include "ps2types.h"

extern void ui_draw_line(s32 r, s32 g, s32 b, s32 x0, s32 y0, s32 x1, s32 y1, s32 thickness, s32 alpha_mode);

/*
 * Draws the 4 edges of a 2D rectangular outline using ui_draw_line.
 */
void ui_draw_box_outline(s32 r, s32 g, s32 b, s32 x0, s32 y0, s32 x1, s32 y1, s32 thickness, s32 alpha_mode)
{
    s32 edge;

    ui_draw_line(r, g, b, x0, y0, x1 + 1, y0, thickness, alpha_mode);

    edge = x1 - (thickness - 1);
    ui_draw_line(r, g, b, edge, y1, edge, y0 - 1, thickness, alpha_mode);

    edge = y1 - (thickness - 1);
    ui_draw_line(r, g, b, x0, edge, x1, edge, thickness, alpha_mode);

    ui_draw_line(r, g, b, x0, y1, x0, y0, thickness, alpha_mode);
}
