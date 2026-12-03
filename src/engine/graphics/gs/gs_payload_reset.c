/* @orig func_0012C600 0x0012C600 */
#include "ps2types.h"
#include "engine/graphics/gs_ot.h"

extern GsOtMgr *g_gs_ot; /* D_001E9AB4 */

/**
 * gs_payload_reset - start the current frame's payload buffer empty: offset = 0,
 * base = payload pool + frame * 0x138800.
 * @orig func_0012C600
 */
void gs_payload_reset(void) {
    g_gs_ot->payload_offset = 0;
    g_gs_ot->payload_base = (u32)g_gs_ot->payload_pool + g_gs_ot->frame * GS_OT_PAYLOAD_BYTES;
}
