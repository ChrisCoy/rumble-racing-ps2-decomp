/* @orig func_001136D0 0x001136D0 */
#include "ps2types.h"

/*
 * Original name: sceMcUnformat
 * Unformats the specified memory card slot.
 * Checks global state/busy flags, sets up parameters, and calls func_0010C5C0.
 */

extern s32 D_001DC058;
extern s32 D_001FBAA4;
extern s32 D_001FBB04;
extern s32 D_001FBB08;
extern u8 D_001FBA80[];
extern u8 D_001FBB00[];
extern u8 D_001FD040[];

extern s32 sceSifCallRpc(void *a0, s32 a1, s32 a2, void *a3, s32 t0, void *t1, s32 t2, s32 t3, s32);

s32 sceMcUnformat(s32 port, s32 slot) {
    s32 result;

    result = D_001DC058;
    if (result != 0) {
        return result;
    }

    result = -100;
    if (D_001FBAA4 == 0) {
        return result;
    }

    D_001FBB04 = port;
    D_001FBB08 = slot;

    result = sceSifCallRpc(D_001FBA80, 0x11, 1, D_001FBB00, 0x30, D_001FD040, 4, 0, 0);
    if (result == 0) {
        D_001DC058 = 0x11;
    }

    return result;
}
