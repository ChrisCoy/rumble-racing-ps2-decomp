/* @orig func_0010EF30 0x0010EF30 */
#include "ps2types.h"

/*
 * scePadInfoComb (func_0010EF30)
 *
 * Checks if the pad driver state is initialized/ready and queries combination
 * information (button/actuator combination mappings) based on combination index
 * and type/slot selection.
 */

extern void *scePadGetDmaStr(s32 port, s32 slot); /* func_0010EB40 */

u32 scePadInfoComb(s32 port, s32 slot, s32 id, s32 val)
{
    extern u8 D_001FA090[];
    u8 *pad;

    // Check if the pad port/slot entry is initialized (port*0x70 + slot*0x1c)
    if (*(u32 *)&D_001FA090[port * 0x70 + slot * 0x1c + 0x10] == 0) {
        return 0;
    }

    pad = (u8 *)scePadGetDmaStr(port, slot);

    // pad[0x72] must be 1 (connected / ready state)
    if (pad[0x72] != 1) {
        return 0;
    }

    // pad[0x64] is combination mode/state (must be >= 2)
    if (pad[0x64] < 2) {
        return 0;
    }

    // id == -1 queries number of combinations
    if (id == -1) {
        return pad[0x6b];
    }

    // id must be less than pad[0x6b]
    if (id >= pad[0x6b]) {
        return 0;
    }

    // Query combination data based on val
    switch (val) {
    case -1:
        return pad[0x40 + id * 4];
    case 0:
        return pad[0x41 + id * 4];
    case 1:
        return pad[0x42 + id * 4];
    case 2:
        return pad[0x43 + id * 4];
    default:
        return 0;
    }
}
