/* @orig func_00113310 0x00113310 */
#include "ps2types.h"

/*
 * sceMcDelete (func_00113310)
 * Deletes a file on the memory card. Checks if an operation is already pending
 * or if the memory card subsystem is uninitialized, copies the filename, and
 * issues an RPC command (0xf) via func_0010C5C0.
 */

extern s32 D_001DC058;
extern s32 D_001FBAA4;
extern u8 D_001FBA80[];
extern u8 D_001FBB44[];
extern u8 D_001FBB30[];
extern u8 D_001FBB34[];
extern u8 D_001FBB38[];
extern u8 D_001FBF43;
extern u8 D_001FD040[];

extern void strncpy(void *dst, const char *src, s32 maxlen);
extern s32 sceSifCallRpc(void *client, s32 cmd, s32 flag, void *send_buf, s32 send_size, void *recv_buf, s32 recv_size, s32 async, s32);

s32 sceMcDelete(s32 port, s32 slot, const char *name) {
    s32 ret;

    ret = D_001DC058;
    if (ret != 0) {
        return ret;
    }

    if (D_001FBAA4 == 0) {
        return -100;
    }

    strncpy(D_001FBB44, name, 0x3ff);

    *(s32 *)D_001FBB30 = port;
    *(s32 *)D_001FBB34 = slot;
    D_001FBF43 = 0;
    *(s32 *)D_001FBB38 = 0;

    ret = sceSifCallRpc(D_001FBA80, 0xf, 1, D_001FBB30, 0x414, D_001FD040, 4, 0, 0);
    if (ret == 0) {
        D_001DC058 = 0xf;
    }

    return ret;
}
