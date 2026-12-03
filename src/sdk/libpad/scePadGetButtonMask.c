/* @orig func_0010F3D0 0x0010F3D0 */
#include "ps2types.h"

extern void *scePadGetDmaStr(s32 port, s32 slot); /* func_0010EB40 */
extern u32 D_001FA090[];

/*
 * func_0010F3D0 (scePadGetButtonMask)
 *
 * Checks if the pad device/slot is active, verifies valid states,
 * and reconstructs a 32-bit button mask from 4 consecutive bytes
 * in little-endian order. Returns 0 if inactive or not in a valid state.
 */
s32 scePadGetButtonMask(s32 port, s32 slot) {
    u8 *pad;
    u32 offset;

    offset = slot * 0x1c + port * 0x70;
    if (*(s32 *)((u8 *)&D_001FA090 + offset + 0x10) == 0) {
        return 0;
    }

    pad = (u8 *)scePadGetDmaStr(port, slot);
    if (pad[0x72] != 1) {
        return 0;
    }

    if (pad[0x64] < 2) {
        return 0;
    }

    if (pad[0x66] < 2) {
        return 0;
    }

    return (pad[0x79]) |
           (pad[0x7a] << 8) |
           (pad[0x7b] << 16) |
           (pad[0x7c] << 24);
}
