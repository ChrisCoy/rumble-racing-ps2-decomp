/* @orig func_0010F538 0x0010F538 */
#include "ps2types.h"

extern s32 scePadGetButtonMask(s32 port, s32 slot); /* func_0010F3D0 */
extern u8 D_001FA090[];

/*
 * scePadInfoPressMode: Checks if pressure-sensitive mode is supported on the given pad port/slot.
 */
s32 scePadInfoPressMode(s32 port, s32 slot) {
    s32 state;

    state = *(s32 *)&D_001FA090[port * 0x70 + slot * 0x1c + 0x10];
    if (state != 0) {
        return (scePadGetButtonMask(port, slot) == 0x3FFFF);
    }

    return 0;
}
