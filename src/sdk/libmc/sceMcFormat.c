/* @orig func_00113280 0x00113280 */
#include "ps2types.h"

/*
 * Callee declarations and global variable references
 */
extern s32 sceSifCallRpc(void *p0, s32 p1, s32 p2, void *p3, s32 p4, void *p5, s32 p6, s32 p7, s32);

extern s32 D_001DC058;
extern s32 D_001FBA80[];
extern s32 D_001FBB00[];
extern u8 D_001FD040[];

/*
 * sceMcFormat
 * Formats a memory card in the specified port and slot.
 */
s32 sceMcFormat(s32 port, s32 slot) {
    s32 ret = D_001DC058;

    if (ret != 0) {
        return ret;
    }

    ret = -100;
    if (*(s32 *)((u8 *)D_001FBA80 + 0x24) == 0) {
        return ret;
    }

    *(s32 *)((u8 *)D_001FBB00 + 4) = port;
    *(s32 *)((u8 *)D_001FBB00 + 8) = slot;

    ret = sceSifCallRpc(D_001FBA80, 0x10, 1, D_001FBB00, 0x30, D_001FD040, 4, 0, 0);
    if (ret == 0) {
        D_001DC058 = 0x10;
    }

    return ret;
}
