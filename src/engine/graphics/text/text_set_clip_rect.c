/* @orig func_0012B810 0x0012B810 */
#include "ps2types.h"

struct TextClipState {
    u8 pad0[0x98];
    u32 x;
    u32 y;
    u32 width;
    u32 height;
};

extern struct TextClipState *D_ffff83c0;

/**
 * Sets the 4-integer clip/viewport rectangle at `g_text_manager+0x98..+0xA4`.
 *
 * @orig func_0012B810
 */
void text_set_clip_rect(u32 x, u32 y, u32 width, u32 height)
{
    volatile struct TextClipState *state = D_ffff83c0;
    state->x = x;
    state->y = y;
    state->width = width;
    state->height = height;
}
