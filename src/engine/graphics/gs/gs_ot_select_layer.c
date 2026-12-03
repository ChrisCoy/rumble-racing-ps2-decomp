/* @orig func_0012C1B0 0x0012C1B0 */
#include "ps2types.h"
#include "engine/graphics/gs_ot.h"

extern GsOtMgr *g_gs_ot; /* D_001E9AB4 */

/**
 * gs_ot_select_layer - make `layer` the current ordering-table layer.
 * The 8 layers are 2 frames x 4: the layer used is
 *     layers + (layer_offset + layer + frame * 4) * 0x2B150
 * and is cached in mgr->current for gs_ot_add_ref / gs_ot_select_bin. 61 callers; the arguments seen are 0, 1 and
 * `activeIndex - 1` (likely one layer per split-screen viewport).
 * @orig func_0012C1B0
 */
void gs_ot_select_layer(s32 layer) {
    GsOtMgr *mgr = g_gs_ot;
    s32 scaled;

    mgr->layer = layer;
    scaled = (mgr->layer_offset + (layer + mgr->frame * GS_OT_LAYERS)) * GS_OT_LAYER_BYTES;
    mgr->current = (GsOtLayer *)((s32)mgr->layers + scaled);
}
