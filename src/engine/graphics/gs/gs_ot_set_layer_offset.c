/* @orig func_0012C1F0 0x0012C1F0 */
#include "ps2types.h"
#include "engine/graphics/gs_ot.h"

/* The original reaches its callee with a frameless tail jump (`j`); the build disables sibling calls
   globally, so enable them here: callees then run at the original stack depth. */
#pragma GCC optimize ("optimize-sibling-calls")
extern GsOtMgr *g_gs_ot; /* D_001E9AB4 */
extern void gs_ot_select_layer(s32 layer); /* func_0012C1B0 */

/**
 * gs_ot_set_layer_offset - set the offset added to the layer index (mgr->layer_offset), then re-select the
 * current layer so mgr->current follows. 19 callers.
 * @orig func_0012C1F0
 */
void gs_ot_set_layer_offset(u32 offset)
{
    g_gs_ot->layer_offset = offset;
    gs_ot_select_layer(g_gs_ot->layer);
}
