/* @orig func_00123200 0x00123200 */
#include "ps2types.h"
#include "engine/platform/pad.h"

extern PadState D_001EF390[];
extern s32 D_001EF388; /* pad tick counter */

/**
 * pad_set_small_motor - enable or disable the DualShock small vibration motor on `port`.
 *
 * Sets act_data[small_motor_idx] to 1/0, updates small_timeout, and marks act_dirty = 1.
 * 3 callers (pad_stop_vibration, func_00174D00, func_001901C0).
 * @orig func_00123200
 */
void pad_set_small_motor(s32 port, s32 enable) {
    PadState *pad = &D_001EF390[port];

    if (pad->vib_enabled != 0 && pad->has_act != 0) {
        u32 idx = pad->small_motor_idx;
        if (idx != 0xFF) {
            if (enable != 0) {
                pad->act_data[idx] = 1;
                pad->small_timeout = D_001EF388 + PAD_VIB_TIMEOUT_TICKS;
            } else {
                pad->act_data[idx] = 0;
                pad->small_timeout = 0;
            }
            pad->act_dirty = 1;
        }
    }
}
