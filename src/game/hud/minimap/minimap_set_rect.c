#include "ps2types.h"

/* Sibling-call tail jump matches the original frameless j func_001C9770. */
#pragma GCC optimize ("optimize-sibling-calls")

extern u8 *D_001ED9F0;                 /* minimap manager (-0x3d00($gp)) */
extern void minimap_build_rect_quads(void *rect);

#define MINIMAP_PLAYER_STRIDE 0x320

/*
 * minimap_set_rect (@orig func_001CAB30)
 *
 * Sets player `player_idx`'s normalized minimap viewport rect (x, y, w, h)
 * and tail-calls func_001C9770 to rebuild its screen transform.
 */
void minimap_set_rect(s32 player_idx, f32 x, f32 y, f32 w, f32 h)
{
    u8 *p = D_001ED9F0 + player_idx * MINIMAP_PLAYER_STRIDE;
    *(f32 *)(p + 0x10) = x;
    *(f32 *)(p + 0x14) = y;
    *(f32 *)(p + 0x18) = w;
    *(f32 *)(p + 0x1c) = h;
    minimap_build_rect_quads(p + 0x10);
}
