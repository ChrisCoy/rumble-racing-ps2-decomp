/* @orig func_00123290 0x00123290 */
#include "ps2types.h"
#include "engine/platform/pad.h"

extern PadState D_001EF390[];
extern s32 D_001EF388; /* pad tick counter */

/**
 * pad_set_large_motor - set the DualShock large vibration motor speed (clamped 0..255) on `port`.
 *
 * Updates act_data[large_motor_idx], sets large_timeout, and marks act_dirty = 1.
 * 2 callers (pad_stop_vibration, func_00174D00).
 * @orig func_00123290
 */
void pad_set_large_motor(s32 port, s32 speed)
{
    PadState *pad = &D_001EF390[port];

    if (pad->vib_enabled == 0 || pad->has_act == 0) {
        return;
    }
    if (pad->large_motor_idx == 0xFF) {
        return;
    }

    if (speed < 0) {
        speed = 0;
    } else if (speed > 0xFF) {
        speed = 0xFF;
    }

    if (speed != 0) {
        pad->act_data[pad->large_motor_idx] = (u8)speed;
        pad->large_timeout = D_001EF388 + PAD_VIB_TIMEOUT_TICKS;
    } else {
        pad->act_data[pad->large_motor_idx] = 0;
        pad->large_timeout = 0;
    }

    pad->act_dirty = 1;
}
