/* @orig func_0010EA88 0x0010EA88 */
#include "ps2types.h"

/*
 * External function declarations
 */
extern s32 sceSifCallRpc(u32 a0, s32 a1, s32 a2, void *a3, s32 t0, void *t1, s32 t2, s32 t3, s32);

/*
 * Global variables / structures
 */
extern u8 D_001FA040[];
extern s32 D_001FA0A0[];
extern u32 D_001FA380[];

/*
 * func_0010EA88 (scePadPortClose)
 *
 * Closes a gamepad port/slot. If currently open (*pPortState != 0), sends
 * a close command (0x0E) via RPC / IPC call func_0010C5C0, and on success clears
 * the state and returns the result code from the response packet.
 */
s32 scePadPortClose(s32 port, s32 slot) {
    s32 *pPortState = (s32 *)((u8 *)D_001FA0A0 + port * 0x70 + slot * 0x1C);

    if (*pPortState != 0) {
        D_001FA380[0] = 0x0E;
        D_001FA380[1] = port;
        D_001FA380[2] = slot;
        D_001FA380[4] = 1;

        if (sceSifCallRpc((u32)D_001FA040, 1, 0, D_001FA380, 0x80, D_001FA380, 0x80, 0, 0) >= 0) {
            *pPortState = 0;
            return D_001FA380[3];
        }
    }

    return 0;
}
