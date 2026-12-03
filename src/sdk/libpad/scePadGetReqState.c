/* @orig func_0010ED88 0x0010ED88 */
#include "ps2types.h"

// Forward declaration of external callee
extern void *scePadGetDmaStr(s32 port, s32 slot); /* func_0010EB40 */

/*
 * func_0010ED88 (scePadGetReqState)
 *
 * Checks if the specified pad port/slot is opened or initialized by looking
 * up the state table at 0x001FA090 + (port * 0x70 + slot * 0x1c) + 0x10.
 * If active, calls func_0010EB40 to get the pad context and returns the request
 * state byte at offset 0x71. Otherwise returns 0.
 */
u8 scePadGetReqState(s32 port, s32 slot)
{
    // Base address calculation: 0x00200000 - 0x5f70 = 0x001fa090
    // Array access: 0x001fa090 + port * 0x70 + slot * 0x1c + 0x10
    u8 *base = (u8 *)0x001FA090;
    s32 offset = port * 0x70 + slot * 0x1c;

    if (*(s32 *)(base + offset + 0x10) != 0) {
        u8 *padContext = (u8 *)scePadGetDmaStr(port, slot);
        return padContext[0x71];
    }

    return 0;
}
