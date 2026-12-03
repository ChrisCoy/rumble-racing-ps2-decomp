/* @orig func_0010E820 0x0010E820 */
#include "ps2types.h"

/*
 * func_0010E820 (scePadEnd)
 *
 * Shuts down the pad subsystem / RPC.
 * Sends command 0xF via RPC call func_0010C5C0, then checks the result code.
 * If successful and status is 1, clears the active flag/handle at D_001DBFA0.
 */

extern s32 D_001FA380;
extern s32 D_001FA38C;
extern u8 D_001FA040[];
extern s32 D_001DBFA0;

extern s32 sceSifCallRpc(void *rpc_client, s32 fno, s32 mode, void *send_buf, s32 send_size, void *recv_buf, s32 recv_size, s32 async, s32);

s32 scePadEnd(void) {
    s32 res;

    D_001FA380 = 0xF;
    if (sceSifCallRpc(D_001FA040, 1, 0, &D_001FA380, 0x80, &D_001FA380, 0x80, 0, 0) < 0) {
        return 0;
    }

    res = D_001FA38C;
    if (res == 1) {
        D_001DBFA0 = 0;
    }
    return res;
}
