/* @orig func_00111C10 0x00111C10 */
#include "ps2types.h"

/*
 * func_00111C10 (sceCdMmode)
 *
 * Configures the CD/DVD drive media mode via an RPC/Sif call.
 */

extern s32 sceCd_scmd_lock_and_bind(s32 command);
extern void sceSifWriteBackDCache(void *buffer, s32 size);
extern s32 sceSifCallRpc(void *client, s32 rpc_num, s32 mode, void *send_buf, s32 send_size, void *recv_buf, s32 recv_size, void *async_data, s32);
extern s32 SignalSema(s32 sema_id);

extern s32 D_001DBFFC;
extern u8 D_001FB440[];
extern u8 D_001FB860[];
extern u32 D_001FB970;

s32 sceCdMmode(s32 mode) {
    u32 *uncached_recv;
    s32 ret;

    if (sceCd_scmd_lock_and_bind(0x22) == 0) {
        return 0;
    }

    D_001FB970 = (u32)mode;
    sceSifWriteBackDCache(&D_001FB970, 4);

    ret = sceSifCallRpc(D_001FB860, 0x22, 0, &D_001FB970, 4, D_001FB440, 4, NULL, 0);
    if (ret < 0) {
        SignalSema(D_001DBFFC);
        return 0;
    }

    uncached_recv = (u32 *)((u32)D_001FB440 | 0x20000000);
    SignalSema(D_001DBFFC);
    return *uncached_recv;
}
