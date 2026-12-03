/* @orig func_0012C1A0 0x0012C1A0 */
#include "ps2types.h"
#include "engine/graphics/gs_ot.h"

/* The original reaches its callee with a frameless tail jump (`j`); the build disables sibling calls
   globally, so enable them here: callees then run at the original stack depth. */
#pragma GCC optimize ("optimize-sibling-calls")
extern GsOtMgr *g_gs_ot; /* D_001E9AB4 */
extern void gs_ot_reset_frame(void); /* func_0012C160 */

/**
 * gs_ot_begin_frame - switch to frame slot `frame` (0 or 1, mgr->frame) and reset its tags and payload buffer.
 * @orig func_0012C1A0
 */
void gs_ot_begin_frame(u32 frame)
{
    g_gs_ot->frame = frame;
    gs_ot_reset_frame();
}
