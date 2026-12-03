/* @orig func_001133E8 0x001133E8 */
#include "ps2types.h"

/*
 * sceMcFlush implementation.
 * Flushes memory card operations if the system state is idle and initialized.
 */

extern s32 D_001DC058;
extern s32 D_001FBAA4;
extern s32 D_001FBB00;
extern u8 D_001FBA80[];
extern u8 D_001FD040[];

extern s32 sceSifCallRpc(void *param1, s32 param2, s32 param3, void *param4, s32 param5, void *param6, s32 param7, s32 param8, s32);

s32 sceMcFlush(s32 fd) {
    s32 ret;

    ret = D_001DC058;
    if (ret == 0) {
        if (D_001FBAA4 == 0) {
            ret = -100;
        } else {
            D_001FBB00 = fd;
            ret = sceSifCallRpc(D_001FBA80, 10, 1, &D_001FBB00, 0x30, D_001FD040, 4, 0, 0);
            if (ret == 0) {
                D_001DC058 = 10;
            }
        }
    }

    return ret;
}
