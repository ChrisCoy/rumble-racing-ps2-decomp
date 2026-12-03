/* @orig func_00123340 0x00123340 */
#include "ps2types.h"
#include "engine/platform/pad.h"

typedef struct PadHasActSlot {
    u8 has_act;
    u8 pad[sizeof(PadState) - 1];
} PadHasActSlot;

extern PadHasActSlot D_001EF3BA[]; /* PadState[0].has_act (+0x2A) */

/**
 * pad_has_vibration - return whether the controller on `port` supports vibration actuators.
 *
 * Caller: func_001901C0.
 * @orig func_00123340
 */
u8 pad_has_vibration(s32 port) {
    return D_001EF3BA[port].has_act;
}
