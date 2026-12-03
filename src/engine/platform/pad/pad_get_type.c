/* @orig func_00123160 0x00123160 */
#include "ps2types.h"
#include "engine/platform/pad.h"

extern u8 D_001EF39C[]; /* PadState[0].pad_type (+0x0C) */

/**
 * pad_get_type - return the controller type byte for `port` (3/4 = DualShock / DualShock 2).
 *
 * 8 callers.
 * @orig func_00123160
 */
u8 pad_get_type(s32 port) {
    return D_001EF39C[port * sizeof(PadState)];
}
