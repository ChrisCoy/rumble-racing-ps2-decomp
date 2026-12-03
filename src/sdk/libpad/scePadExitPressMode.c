/* @orig func_0010F5F0 0x0010F5F0 */
#include "ps2types.h"

/*
 * scePadExitPressMode
 * Checks state/flag at offset in pad structure; if active/non-zero, calls func_0010F488(port, slot, 0).
 * Otherwise returns 0.
 */

extern s32 scePadSetButtonInfo(s32 port, s32 slot, s32 mode);

s32 scePadExitPressMode(s32 port, s32 slot) {
    /* 
     * Struct base address: 0x00200000 - 0x5f70 = 0x001FA090
     * Index calculation:
     *   offset = port * 0x70 + slot * 0x1c
     *   pad_entry = (u8 *)0x001FA090 + offset
     *   check: *(s32 *)(pad_entry + 0x10) != 0
     */
    extern u8 D_001FA090[];
    s32 offset = port * 0x70 + slot * 0x1c;

    if (*(s32 *)&D_001FA090[offset + 0x10] != 0) {
        return scePadSetButtonInfo(port, slot, 0);
    }

    return 0;
}
