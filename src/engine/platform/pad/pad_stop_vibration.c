/* @orig func_001233B0 0x001233B0 */
#include "ps2types.h"
#include "engine/platform/pad.h"

extern void pad_set_small_motor(s32 port, s32 enable); /* func_00123200 */
extern void pad_set_large_motor(s32 port, s32 speed); /* func_00123290 */
extern void scePadSetActDirect(s32 port, s32 slot, void *act_data); /* func_0010CE78 */

extern PadState D_001EF390[];

/**
 * pad_stop_vibration - turn off both vibration motors on `port` and flush immediately via scePadSetActDirect.
 *
 * 2 callers (pad_stop_all_vibration, pad_set_vibration_enabled).
 * @orig func_001233B0
 */
void pad_stop_vibration(s32 port)
{
    PadState *pad;

    pad_set_small_motor(port, 0);
    pad_set_large_motor(port, 0);

    pad = &D_001EF390[port];
    if (pad->act_dirty != 0) {
        scePadSetActDirect(port, 0, pad->act_data);
        pad->act_dirty = 0;
    }
}
