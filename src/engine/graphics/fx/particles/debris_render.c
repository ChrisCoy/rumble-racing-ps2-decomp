/* @orig func_001C2C70 0x001C2C70 */
#include "ps2types.h"
/* Tail-call thunk: keep frameless jump to match original stack depth. */
#pragma GCC optimize ("optimize-sibling-calls")

extern s32 D_001F4B90; /* debris double-buffer ping-pong index */
extern u32 g_camera;
extern void debris_submit_vif_batches(u32 cam, void *xform, u32 flags, u32 expf, u32 buf_a, u32 buf_b);

/* Submits an active debris instance's 'ExpF' packet buffer for rendering. */
void debris_render(u8 *debris)
{
    u8 *buf_pair = debris + (D_001F4B90 << 3);
    u8 *part = *(u8 **)(debris + 8);
    debris_submit_vif_batches(g_camera, debris + 0x10, 0, *(u32 *)(part + 0x68), *(u32 *)(buf_pair + 0x20), *(u32 *)(buf_pair + 0x24));
}
