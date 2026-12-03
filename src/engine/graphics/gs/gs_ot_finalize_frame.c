/* @orig func_0012BB70 0x0012BB70 */
#include "ps2types.h"
#include "engine/graphics/gs_ot.h"

extern void gs_ot_finalize_layer(u32 arg0);
extern GsOtMgr *g_gs_ot_gp;

/**
 * gs_ot_finalize_frame - gs_ot_finalize_layer for each of the 4 layers of the current frame
 * (frame start = layers + frame * 4 * 0x2B150). Reads the manager through the gp-relative twin g_gs_ot_gp.
 * Only caller: gs_ot_kick.
 * @orig func_0012BB70
 */
void gs_ot_finalize_frame(void) {
    u32 val = (u32)g_gs_ot_gp->layers + g_gs_ot_gp->frame * (GS_OT_LAYERS * GS_OT_LAYER_BYTES);
    s32 i;

    for (i = 0; i < 4; i++) {
        gs_ot_finalize_layer(val);
        val += 0x2b150;
    }
}
