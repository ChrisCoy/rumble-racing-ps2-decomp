/* @orig func_0012C270 0x0012C270 */
#include "ps2types.h"
#include "engine/graphics/gs_ot.h"

/* The original reaches its callee with a frameless tail jump (`j`); the build disables sibling calls
   globally, so enable them here: callees then run at the original stack depth. */
#pragma GCC optimize ("optimize-sibling-calls")
extern void gs_ot_select_bin(void); /* func_0012BBD0 */

/**
 * gs_ot_set_mode - choose where gs_ot_add_ref inserts: mode 0 = by depth (`depth` picks the bin), 1 = the head
 * list (first bin), 2 = the tail list (end tag). Stores mgr->mode / mgr->depth, then gs_ot_select_bin refreshes the
 * insertion pointers. 58 callers.
 * @orig func_0012C270
 */
void gs_ot_set_mode(u8 mode, f32 depth) {
    GsOtMgr *mgr = *(GsOtMgr * volatile *)(ps2_gp - 0x7C3C);
    mgr->mode = mode;
    mgr->depth = depth;
    gs_ot_select_bin();
}
