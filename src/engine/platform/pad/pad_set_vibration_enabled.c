/* @orig func_00123430 0x00123430 */
#include "ps2types.h"
#include "engine/platform/pad.h"

extern void pad_stop_vibration(s32 port); /* func_001233B0 */

typedef struct PadVibEnableSlot {
    s32 vib_enabled;
    u8 pad[sizeof(PadState) - 4];
} PadVibEnableSlot;

extern PadVibEnableSlot D_001EF394[]; /* PadState[0].vib_enabled (+0x04) */

/**
 * pad_set_vibration_enabled - enable or disable (and stop) controller vibration on `port`.
 *
 * 3 callers (func_00165260, func_001901C0, func_001A5340).
 * @orig func_00123430
 */
void pad_set_vibration_enabled(s32 port, s32 enable)
{
    if (enable != 0) {
        D_001EF394[port].vib_enabled = 1;
    } else {
        pad_stop_vibration(port);
        D_001EF394[port].vib_enabled = 0;
    }
}
