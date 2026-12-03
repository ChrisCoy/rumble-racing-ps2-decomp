/* @orig func_001119B8 0x001119B8 */
#include "ps2types.h"

/*
 * Original name: sceCdGetError
 * Obtains the CD/DVD error status via an RPC call.
 */

extern s32 sceCd_scmd_lock_and_bind(s32 cmd);
extern s32 sceSifCallRpc(u32 rpc_cmd, s32 a1, s32 a2, s32 a3, s32 t0, void *buf, s32 size, s32 t3, s32);
extern s32 SignalSema(s32 sema_id);

extern s32 D_001DBFFC;

s32 sceCdGetError(void) {
    void *buf;
    s32 res;

    if (sceCd_scmd_lock_and_bind(3) == 0) {
        return -1;
    }

    buf = (void *)0x001FB440;
    res = sceSifCallRpc(0x001FB860, 4, 0, 0, 0, buf, 4, 0, 0);

    if (res < 0) {
        SignalSema(D_001DBFFC);
        return -1;
    }

    SignalSema(D_001DBFFC);
    return *(volatile s32 *)((u32)buf | 0x20000000);
}
