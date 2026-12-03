/* @orig func_0010F050 0x0010F050 */
#include "ps2types.h"

/* Callee declarations */
extern u8 *scePadGetDmaStr(s32 port, s32 slot);

/* Global state array */
extern u8 D_001FA090[];

/**
 * scePadInfoMode - query controller mode / capability info.
 *
 * @param port  Controller port
 * @param slot  Controller slot
 * @param term  Info term / query type (1: mode ID, 2: curr mode, 3: num modes, 4: mode table / count)
 * @param offs  Offset / index into mode table (when term == 4)
 * @return Info value requested, or 0 on error/invalid
 */
u32 scePadInfoMode(s32 port, s32 slot, s32 term, s32 offs)
{
    /* Check if pad slot is initialized / active */
    if (*(s32 *)&D_001FA090[port * 0x70 + slot * 0x1c + 0x10] == 0) {
        return 0;
    }

    u8 *pad = scePadGetDmaStr(port, slot);

    /* State checks */
    if (pad[0x72] != 1) {
        return 0;
    }
    if (pad[0x71] == 2) {
        return 0;
    }

    if (term == 2) {
        if (pad[0x64] == 1) {
            return 0;
        }
        offs = (s32)pad[0x69];
        return *(u16 *)&pad[offs * 2 + 0x50];
    }

    if (term < 3) {
        if (term == 1) {
            if (pad[0x65] != 0xF3) {
                return (u32)(pad[0x65] >> 4);
            }
            return 0;
        }
        return 0;
    }

    if (term == 3) {
        if (pad[0x64] == 1) {
            return 0;
        }
        return (u32)pad[0x69];
    }

    if (term == 4) {
        if (pad[0x64] == 1) {
            return 0;
        }
        if (offs == -1) {
            return (u32)pad[0x68];
        }
        if (offs < (s32)(u32)pad[0x68]) {
            return *(u16 *)&pad[offs * 2 + 0x50];
        }
        return 0;
    }

    return 0;
}
