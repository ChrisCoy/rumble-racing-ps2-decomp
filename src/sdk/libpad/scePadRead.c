/* @orig func_0010EBF0 0x0010EBF0 */
#include "ps2types.h"

/* Forward declarations */
s32 scePadRead(s32 port, s32 slot, u8 *rdata);
extern void *scePadGetDmaStr(s32 port, s32 slot); /* func_0010EB40 */
extern void memcpy(u8 *rdata, void *state, s32 len); /* func_001195E0 */

/* Structures & Globals */
struct PadSlot {
    u8 pad[0x10];
    s32 state;
    u8 pad2[0x8];
};

struct PadPort {
    struct PadSlot slots[4]; /* 0x1c bytes per slot, 4 slots = 0x70 bytes */
};

extern struct PadPort D_001FA090[];

/**
 * scePadRead - Reads data from a PlayStation 2 controller pad.
 *
 * Checks if the pad slot is active/initialized. If inactive (0), returns 0.
 * Otherwise, retrieves the pad state pointer via func_0010EB40, passes the
 * buffer to func_001195E0, and returns the length/status at offset 0x60.
 */
s32 scePadRead(s32 port, s32 slot, u8 *rdata)
{
    if (D_001FA090[port].slots[slot].state != 0) {
        u8 *padState = (u8 *)scePadGetDmaStr(port, slot);
        s32 len = *(s32 *)(padState + 0x60);

        memcpy(rdata, padState, len);
        return *(s32 *)(padState + 0x60);
    }

    return 0;
}
