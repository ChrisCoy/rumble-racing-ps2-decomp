/* @orig func_001128C8 0x001128C8 */
#include "ps2types.h"

/*
 * sceMcOpen implementation.
 * Opens a file on the Memory Card using an RPC / SifCall mechanism.
 */

extern s32 D_001DC058;
extern s32 D_001FBAA4;
extern u8 D_001FBA80[];
extern u8 D_001FBB44[];
extern u32 D_001FBB30;
extern u32 D_001FBB34;
extern u32 D_001FBB38;
extern u8 D_001FBF43;
extern u8 D_001FD040[];

extern char *strncpy(u8 *dst, const char *src, s32 maxlen);
extern s32 sceSifCallRpc(void *client, s32 rpc_num, s32 mode, void *send_buf, s32 send_size, void *recv_buf, s32 recv_size, void *end_func, s32);

s32 sceMcOpen(s32 port, s32 slot, const char *name, s32 mode) {
    s32 ret;

    ret = D_001DC058;
    if (ret == 0) {
        if (D_001FBAA4 == 0) {
            ret = -100;
        } else {
            strncpy(D_001FBB44, name, 0x3FF);
            D_001FBB30 = (u32)port;
            D_001FBB38 = (u32)mode;
            D_001FBB34 = (u32)slot;
            D_001FBF43 = 0;

            ret = sceSifCallRpc(D_001FBA80, 2, 1, &D_001FBB30, 0x414, D_001FD040, 4, 0, 0);
            if (ret == 0) {
                D_001DC058 = 2;
            }
        }
    }

    return ret;
}
