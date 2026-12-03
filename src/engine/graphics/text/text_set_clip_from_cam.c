/* @orig func_0012B830 0x0012B830 */
#include "ps2types.h"

/* The original reaches its callee with a frameless tail jump (`j`); the build disables sibling calls
   globally, so enable them here: callees then run at the original stack depth. */
#pragma GCC optimize ("optimize-sibling-calls")

extern void text_set_clip_rect(s32 x, s32 y, s32 width, s32 height); /* func_0012B810 */

/**
 * Converts a camera object's float viewport rect (+0x438, +0x43C, +0x428, +0x42C)
 * to integers and tail-calls text_set_clip_rect.
 *
 * @orig func_0012B830
 */
void text_set_clip_from_cam(u8 *camera)
{
    s32 x = (s32)*(f32 *)(camera + 0x438);
    s32 y = (s32)*(f32 *)(camera + 0x43c);
    s32 w = (s32)*(f32 *)(camera + 0x428);
    s32 h = (s32)*(f32 *)(camera + 0x42c);
    text_set_clip_rect(x, y, w, h);
}
