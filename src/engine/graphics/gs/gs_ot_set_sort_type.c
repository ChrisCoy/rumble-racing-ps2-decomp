/* @orig func_0012C210 0x0012C210 */
#include "ps2types.h"
#include "engine/graphics/gs_ot.h"

extern GsOtMgr *g_gs_ot; /* D_001E9AB4 */

/**
 * gs_ot_set_sort_type - set the depth-mapping type (layer->sort_type, read by gs_ot_select_bin) of the CURRENT
 * layer in both frame slots, so the choice survives the frame flip.
 * @orig func_0012C210
 */
void gs_ot_set_sort_type(u32 sort_type)
{
    s32 i;
    for (i = 0; i < GS_OT_FRAMES; i++) {
        GsOtMgr *mgr = g_gs_ot;
        u32 base = (u32)mgr->layers;
        u32 off = ((u32)mgr->layer_offset + (u32)mgr->layer + (u32)(i * GS_OT_LAYERS)) * (u32)GS_OT_LAYER_BYTES;
        *(s32 *)(base + off + GS_OT_SORT_TYPE_OFFSET) = sort_type;
    }
}
