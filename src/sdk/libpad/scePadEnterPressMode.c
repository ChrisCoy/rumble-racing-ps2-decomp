/* @orig func_0010F598 0x0010F598 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern s32 scePadSetButtonInfo(s32 port, s32 slot, s32 param);

/*
 * scePadEnterPressMode (0x0010F598)
 *
 * Checks pad status/state buffer at D_001FA090 + (port * 0x70) + (slot * 0x1C).
 * If state at offset +0x10 is non-zero, calls func_0010F488(port, slot, 0xFFF).
 * Otherwise returns 0.
 */
s32 scePadEnterPressMode(s32 port, s32 slot) {
    u8 *padInfo;

    /*
     * Address calculation:
     * Base: 0x001FA090 (0x200000 - 0x5F70)
     * Offset: port * 0x70 + slot * 0x1C
     * Check field at offset +0x10
     */
    padInfo = (u8 *)(0x001FA090 + port * 0x70 + slot * 0x1C);

    if (*(s32 *)(padInfo + 0x10) != 0) {
        return scePadSetButtonInfo(port, slot, 0xFFF);
    }

    return 0;
}
