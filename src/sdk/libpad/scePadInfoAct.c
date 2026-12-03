/* @orig func_0010EE10 0x0010EE10 */
#include "ps2types.h"

/*
 * scePadInfoAct implementation:
 * Retrieves actuator information for a controller port/slot.
 */

extern u8 *scePadGetDmaStr(s32 port, s32 slot);
extern u32 D_001FA090[];

struct PadActData {
    u8 data[4];
};

struct PadState {
    u8 pad0[0x30];
    struct PadActData actData[6];
    u8 pad1[0x64 - 0x48];
    u8 state;
    u8 pad2[0x6a - 0x65];
    u8 actCount;
    u8 pad3[0x72 - 0x6b];
    u8 openFlag;
};

s32 scePadInfoAct(s32 port, s32 slot, s32 actNo, s32 term) {
    if (*(s32 *)((u8 *)D_001FA090 + port * 0x70 + slot * 0x1c + 0x10) != 0) {
        struct PadState *pad = (struct PadState *)scePadGetDmaStr(port, slot);

        if (pad->openFlag != 1) {
            return 0;
        }

        if (pad->state < 2) {
            return 0;
        }

        if (actNo < pad->actCount) {
            if (actNo == -1) {
                return pad->actCount;
            }

            if (term == 2) {
                return pad->actData[actNo].data[1];
            }
            if (term < 3) {
                if (term == 1) {
                    return pad->actData[actNo].data[0];
                }
                return 0;
            }
            if (term == 3) {
                return pad->actData[actNo].data[2];
            }
            if (term == 4) {
                return pad->actData[actNo].data[3];
            }
        }
    }
    return 0;
}
