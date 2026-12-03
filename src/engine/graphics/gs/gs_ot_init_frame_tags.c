/* @orig func_0012C3F0 0x0012C3F0 */
#include "ps2types.h"
#include "engine/graphics/gs_ot.h"

extern void gs_ot_init_layer_tags(s32 layer); /* func_0012C470 */
extern GsOtMgr *g_gs_ot; /* D_001E9AB4 */

/**
 * gs_ot_init_frame_tags - rebuild the bin tags of the 4 layers of the current frame
 * (frame start = layers + frame * 4 * 0x2B150, layer step 0x2B150).
 * @orig func_0012C3F0
 */
void gs_ot_init_frame_tags(void) {
    s32 base;
    s32 i;
    base = (s32)g_gs_ot->layers + g_gs_ot->frame * (GS_OT_LAYERS * GS_OT_LAYER_BYTES);
    for (i = 0; i < GS_OT_LAYERS; i++) {
        gs_ot_init_layer_tags(base);
        base += GS_OT_LAYER_BYTES;
    }
}
