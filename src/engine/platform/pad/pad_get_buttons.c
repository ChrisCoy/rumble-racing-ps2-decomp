/* @orig func_00123110 0x00123110 */
#include "ps2types.h"
#include "engine/platform/pad.h"

extern u8 D_001EF392[];         /* PadState[0].connected (+0x02) */
extern PadReadBuf D_001EF600[];

/**
 * pad_get_buttons - return the 16-bit button bitmask for `port` if connected, else 0.
 *
 * 4 callers.
 * @orig func_00123110
 */
u32 pad_get_buttons(s32 port) {
    u32 buttons = 0;
    if (D_001EF392[port * sizeof(PadState)] != 0) {
        buttons = D_001EF600[port].buttons;
    }
    return buttons;
}
