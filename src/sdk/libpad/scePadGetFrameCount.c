/* @orig func_0010EBA0 0x0010EBA0 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern void *scePadGetDmaStr(s32 port, s32 slot); /* func_0010EB40 */

/*
 * External data / buffers
 * Address: 0x001FA090 (0x00200000 - 0x5F70)
 */
extern u8 D_001FA090[];

/*
 * func_0010EBA0 (scePadGetFrameCount)
 *
 * Checks if the pad device/slot is initialized or active by computing an offset
 * into D_001FA090 based on port ($a0) and slot ($a1).
 * Specifically:
 *   offset = (port * 0x70) + (slot * 0x1C)
 * Note:
 *   0x70c31818 is 'mult $a2, $v1' (or mult1/madd), multiplying port by 0x70.
 *   0x00a42018 is 'mult $a1, $a0' (or madd), multiplying slot by 0x1C.
 * If the word at D_001FA090 + offset + 0x10 is non-zero, it calls func_0010EB40(port, slot)
 * and returns the word at offset 0x58 from the returned pointer.
 * Otherwise, returns 0.
 */
s32 scePadGetFrameCount(s32 port, s32 slot) {
    s32 offset = (port * 0x70) + (slot * 0x1C);
    u32 *state = (u32 *)&D_001FA090[offset];

    if (state[4] != 0) { /* offset 0x10 */
        u8 *pad = (u8 *)scePadGetDmaStr(port, slot);
        return *(s32 *)(pad + 0x58);
    }

    return 0;
}
