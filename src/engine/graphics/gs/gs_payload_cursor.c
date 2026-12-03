/* @orig func_0012C750 0x0012C750 */
#include "ps2types.h"
#include "engine/graphics/gs_ot.h"

extern GsOtMgr *g_gs_ot; /* D_001E9AB4 */

/**
 * gs_payload_cursor - uncached pointer ((base + offset * 16) | 0x30000000) to the next free payload quadword.
 * Callers write packet data straight there, then call gs_payload_commit with the quadword count.
 * @orig func_0012C750
 */
u32 gs_payload_cursor(void) {
    GsOtMgr *mgr = g_gs_ot;
    return (mgr->payload_base + ((u32)mgr->payload_offset << 4)) | 0x30000000U;
}
