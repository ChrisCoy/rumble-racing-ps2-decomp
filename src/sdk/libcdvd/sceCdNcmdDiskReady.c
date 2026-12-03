/* @orig func_00110428 0x00110428 */
#include "ps2types.h"

/*
 * Original name: sceCdNcmdDiskReady
 * Checks or waits for non-blocking CD/DVD command disk ready status.
 */

extern s32 sceCd_ncmd_lock_and_bind(s32 mode);
extern s32 sceSifCallRpc(u32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, void *arg5, s32 arg6, s32 arg7, s32);
extern s32 SignalSema(s32 sema);

extern s32 D_001DBFF8;

s32 sceCdNcmdDiskReady(void) {
    void *buf;

    if (sceCd_ncmd_lock_and_bind(2) == 0) {
        return 0;
    }

    buf = (void *)0x001FA480;
    if (sceSifCallRpc(0x001FA700, 0xE, 0, 0, 0, buf, 4, 0, 0) < 0) {
        SignalSema(D_001DBFF8);
        return 0;
    }

    SignalSema(D_001DBFF8);
    return *(volatile s32 *)((u32)buf | 0x20000000);
}
