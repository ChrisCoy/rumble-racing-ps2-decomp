/* @orig func_00112840 0x00112840 */
#include "ps2types.h"

/*
 * sceMcGetSlotMax
 *
 * Checks initialization/busy status, sets up the request parameter
 * (port number in D_001FBB04), calls the underlying RPC function
 * func_0010C5C0 with command 0x15, and returns the result (or max slots from D_001FD040).
 */

extern s32 D_001DC058;
extern s32 D_001FBAA4;
extern void *D_001FBA80;
extern s32 D_001FBB04;
extern void *D_001FBB00;
extern s32 D_001FD040;

extern s32 sceSifCallRpc(void *client, s32 cmd, s32 rpc_flag, void *send_buf, s32 send_size, void *recv_buf, s32 recv_size, s32 callback, s32);

s32 sceMcGetSlotMax(s32 port) {
    s32 err = D_001DC058;

    if (err != 0) {
        return -100 - err;
    }

    if (D_001FBAA4 == 0) {
        return -100;
    }

    D_001FBB04 = port;

    err = sceSifCallRpc(&D_001FBA80, 0x15, 0, &D_001FBB00, 0x30, &D_001FD040, 4, 0, 0);
    if (err == 0) {
        return D_001FD040;
    }

    return err;
}
