/* @orig func_0010EC70 0x0010EC70 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern u8 *scePadGetDmaStr(s32 port, s32 slot);

/*
 * Global array / table at 0x001FA090 (with offset 0x10 -> 0x001FA0A0)
 */
extern s32 D_001FA090[];

/*
 * scePadGetState - Gets current state of the pad (port, slot).
 * Returns pad state (0x63 = 99 = SCE_PAD_STATE_DISCONN, 6 = SCE_PAD_STATE_EXECCMD, 5 = SCE_PAD_STATE_STABLE, etc.)
 */
s32 scePadGetState(s32 port, s32 slot) {
    s32 state = 0x63;
    s32 offset = slot * 0x1c + port * 0x70;

    if (*(s32 *)((u8 *)D_001FA090 + offset + 0x10) != 0) {
        u8 *pad = scePadGetDmaStr(port, slot);
        state = pad[0x70];
        if (state == 6) {
            if (pad[0x71] == 2) {
                state = 5;
            } else {
                state = pad[0x70];
            }
        }
    }

    return state;
}
