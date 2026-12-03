/* @orig func_001129E8 0x001129E8 */
#include "ps2types.h"

/*
 * Global variables referenced:
 * 0x001DC058 (0x001E0000 - 0x3FA8)
 * 0x001FBA80 (0x00200000 - 0x4580)
 * 0x001FBAA4 (0x001FBA80 + 0x24)
 * 0x001FBB00 (0x00200000 - 0x4500)
 * 0x001FD040 (0x00200000 - 0x2FC0)
 */
extern s32 D_001DC058;
extern s32 D_001FBAA4;
extern s32 D_001FBB00;
extern u8 D_001FBA80[];
extern u8 D_001FD040[];

extern s32 sceSifCallRpc(void *a0, s32 a1, s32 a2, void *a3, s32 t0, void *t1, s32 t2, s32 sp0, s32);

/*
 * sceMcClose - Closes an open memory card file.
 * Returns 0 on success, or negative error code / existing status.
 */
s32 sceMcClose(s32 fd) {
    s32 status = D_001DC058;

    if (status == 0) {
        if (D_001FBAA4 == 0) {
            return -100;
        }

        D_001FBB00 = fd;
        status = sceSifCallRpc(D_001FBA80, 3, 1, &D_001FBB00, 0x30, D_001FD040, 4, 0, 0);
        if (status == 0) {
            D_001DC058 = 3;
        }
    }

    return status;
}
