/* @orig func_00113028 0x00113028 */
#include "ps2types.h"

/*
 * sceMcGetDir
 *
 * Checks if a memory card operation is already in progress and if the driver is initialized.
 * Prepares parameters at D_001FBB30 (including copying the directory pattern / name via func_0011B190),
 * clears the entry buffer via func_0010BCB0, and initiates an asynchronous RPC / command via func_0010C5C0.
 */

extern s32 D_001DC058;
extern s32 D_001FBAA4;
extern u8 D_001FBA80[];
extern u8 D_001FBB30[];
extern u8 D_001FD040[];

extern char *strncpy(u8 *dst, const char *src, s32 maxlen);
extern void sceSifWriteBackDCache(void *buf, s32 size);
extern s32 sceSifCallRpc(void *p0, s32 cmd, s32 p2, void *p3, s32 p4, void *p5, s32 p6, s32 p7, s32);

s32 sceMcGetDir(s32 port, s32 slot, const char *name, s32 flags, s32 maxent, void *buf)
{
    s32 ret;

    ret = D_001DC058;
    if (ret != 0) {
        return ret;
    }

    if (D_001FBAA4 == 0) {
        return -100;
    }

    *(s32 *)&D_001FBB30[0] = port;
    *(s32 *)&D_001FBB30[4] = slot;
    *(s32 *)&D_001FBB30[8] = flags;
    *(s32 *)&D_001FBB30[12] = maxent;
    *(void **)&D_001FBB30[16] = buf;

    strncpy(&D_001FBB30[20], name, 1023);
    D_001FBB30[1043] = 0;

    sceSifWriteBackDCache(buf, maxent << 6);

    ret = sceSifCallRpc(D_001FBA80, 13, 1, D_001FBB30, 1044, D_001FD040, 4, 0, 0);
    if (ret == 0) {
        D_001DC058 = 13;
    }

    return ret;
}
