/* @orig func_0010F240 0x0010F240 */
#include "ps2types.h"

/* Forward declarations */
extern void *scePadGetDmaStr(s32 port, s32 slot); /* func_0010EB40 */
extern void _send_to_iop(s32 port, s32 slot); /* func_0010E510 */

/*
 * scePadSetActDirect (0x0010F240)
 *
 * Sets the actuator (vibration) direct parameters for a pad controller.
 * Copies 6 actuator bytes into the slot's control buffer and queues the update.
 * Returns 1 on success, 0 if pad state is not ready.
 */
s32 scePadSetActDirect(s32 port, s32 slot, const u8 *actData) {
    u8 *state = (u8 *)scePadGetDmaStr(port, slot);

    if (state[0x72] != 1) {
        return 0;
    }

    {
        /* Structure/pointer table located at 0x001FA090 */
        u8 **slotTable = (u8 **)(0x001FA090 + port * 0x70 + slot * 0x1C);
        u8 *slotData = slotTable[1];
        s32 i;

        for (i = 0; i < 6; i++) {
            slotData[0xC + i] = actData[i];
        }

        *(s32 *)(slotData + 4) = 1;
        *(s32 *)(slotData + 8) = 6;

        _send_to_iop(port, slot);
    }

    return 1;
}
