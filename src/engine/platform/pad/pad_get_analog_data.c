/* @orig func_00123190 0x00123190 */
#include "ps2types.h"
#include "engine/platform/pad.h"

extern u8 D_001EF390[]; /* PadState[2] */
extern u8 D_001EF600[]; /* PadReadBuf[2] */

/**
 * pad_get_analog_data - return pointer to the analog stick bytes for `port`, or NULL if unavailable.
 *
 * Requires controller type 3 or 4 (DualShock / DualShock 2) and connected != 0.
 * 2 callers (func_00173D30, func_001C80A0).
 * @orig func_00123190
 */
void *pad_get_analog_data(s32 port)
{
    const PadState *pad = (const PadState *)(D_001EF390 + port * sizeof(PadState));
    u8 type = pad->pad_type;
    if (type != 3u && type != 4u) {
        return NULL;
    }
    if (pad->connected == 0u) {
        return NULL;
    }
    return D_001EF600 + (port << 5) + __builtin_offsetof(PadReadBuf, analog);
}
