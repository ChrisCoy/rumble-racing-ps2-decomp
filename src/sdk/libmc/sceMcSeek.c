/* @orig func_00112A78 0x00112A78 */
#include "ps2types.h"

/*
 * sceMcSeek implementation.
 * Seeks within an open memory card file.
 * Checks driver busy status and initialization, fills a request struct,
 * calls the RPC transfer function (func_0010C5C0), and sets busy status to 4 on success.
 */

extern s32 D_001DC058;
extern s32 D_001FBA80[];
extern s32 D_001FBB00[];
extern u8 D_001FD040[];

extern s32 sceSifCallRpc(void *param1, s32 param2, s32 param3, void *param4, s32 param5, void *param6, s32 param7, s32 param8, s32);

s32 sceMcSeek(s32 fd, s32 offset, s32 origin) {
    s32 status = D_001DC058;

    if (status != 0) {
        return status;
    }

    if (D_001FBA80[9] == 0) {
        return -100;
    }

    D_001FBB00[0] = fd;
    D_001FBB00[4] = offset;
    D_001FBB00[5] = origin;

    status = sceSifCallRpc(D_001FBA80, 4, 1, D_001FBB00, 0x30, D_001FD040, 4, 0, 0);
    if (status == 0) {
        D_001DC058 = 4;
    }

    return status;
}
