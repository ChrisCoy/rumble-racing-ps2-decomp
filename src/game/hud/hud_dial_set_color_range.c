#include "ps2types.h"

/* Sibling-call tail jump matches the original frameless j hud_dial_rebuild_colors. */
#pragma GCC optimize ("optimize-sibling-calls")

extern void hud_dial_rebuild_colors(void *dial); /* func_001D4AF0 */

/*
 * hud_dial_set_color_range (@orig func_001D4BA0)
 *
 * Sets the dial's start (+0x5D0) and end (+0x5E0) RGBA colors and rebuilds
 * the 12-segment gradient table.
 */
void hud_dial_set_color_range(u8 *dial, const u32 *start_rgba, const u32 *end_rgba)
{
    u32 *d1 = (u32 *)(dial + 0x5d0);
    u32 *d2 = (u32 *)(dial + 0x5e0);
    d1[0] = start_rgba[0]; d1[1] = start_rgba[1]; d1[2] = start_rgba[2]; d1[3] = start_rgba[3];
    d2[0] = end_rgba[0];   d2[1] = end_rgba[1];   d2[2] = end_rgba[2];   d2[3] = end_rgba[3];
    hud_dial_rebuild_colors(dial);
}
