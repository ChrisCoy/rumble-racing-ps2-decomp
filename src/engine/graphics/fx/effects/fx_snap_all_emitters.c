/* @orig func_001361E0 0x001361E0 */
#include "ps2types.h"

/* Sibling-call tail jump matches the original frameless j fx_emitters_snap_to_ground. */
#pragma GCC optimize ("optimize-sibling-calls")

extern void fx_emitters_snap_to_ground(void); /* func_0012FAD0 */

/*
 * fx_snap_all_emitters (@orig func_001361E0)
 *
 * Tail-jump wrapper that snaps all active FX emitters to track ground height.
 */
void fx_snap_all_emitters(void)
{
    fx_emitters_snap_to_ground();
}
