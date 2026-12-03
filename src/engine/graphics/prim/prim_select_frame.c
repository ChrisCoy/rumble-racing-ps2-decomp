/* @orig func_0016FD30 0x0016FD30 */
#include "ps2types.h"
#include "engine/graphics/prim.h"

/* The original reaches its callee with a frameless tail jump (`j`); the build disables sibling calls
   globally, so enable them here: callees then run at the original stack depth. */
#pragma GCC optimize ("optimize-sibling-calls")

extern PrimContext *g_prim_ctx; /* D_001EB0B0 */
extern void prim_reset_buffer(void); /* func_0016FD40 */

/**
 * prim_select_frame - select active double-buffer half (0 or 1) and reset the GIF packet cursor.
 *
 * 4 callers (prim_init, func_00166CB0, func_001A0040, func_001D0050).
 * @orig func_0016FD30
 */
void prim_select_frame(u32 frame_idx)
{
    g_prim_ctx->frame_idx = (s32)frame_idx;
    prim_reset_buffer();
}
