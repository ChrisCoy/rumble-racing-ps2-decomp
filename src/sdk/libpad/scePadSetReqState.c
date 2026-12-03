/* @orig func_0010ED20 0x0010ED20 */
#include "ps2types.h"

extern u8 *scePadGetDmaStr(s32 port, s32 slot); /* func_0010EB40 */

/*
 * scePadSetReqState (0x0010ED20)
 * Sets the request state byte of a controller pad.
 *
 * Parameters:
 *   port - controller port (0 or 1)
 *   slot - controller slot
 *   state - new request state value to store at offset 0x71
 *
 * Returns 1 on success, or 0 if the pad handle/state pointer at the table is NULL.
 */
s32 scePadSetReqState(s32 port, s32 slot, u8 state) {
    u8 *pad;

    if (*(s32 *)((port * 0x70) + (slot * 0x1C) + 0x001FA0A0) == 0) {
        return 0;
    }

    pad = scePadGetDmaStr(port, slot);
    pad[0x71] = state;
    return 1;
}
