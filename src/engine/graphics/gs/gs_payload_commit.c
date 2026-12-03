/* @orig func_0012C770 0x0012C770 */
#include "ps2types.h"
#include "engine/graphics/gs_ot.h"

extern void gs_ot_add_ref(void *dest, s32 count); /* func_0012C290 */
extern GsOtMgr *g_gs_ot; /* D_001E9AB4 */

/**
 * gs_payload_commit - reference the `count` quadwords the caller wrote at gs_payload_cursor() in the current
 * layer (gs_ot_add_ref) and advance the payload offset past them. 9 callers.
 * @orig func_0012C770
 */
void gs_payload_commit(s32 count)
{
    if (count != 0) {
        GsOtMgr *mgr = g_gs_ot;
        gs_ot_add_ref(mgr->payload_base_ptr + (mgr->payload_offset << 4), count);
        g_gs_ot->payload_offset += count;
    }
}
