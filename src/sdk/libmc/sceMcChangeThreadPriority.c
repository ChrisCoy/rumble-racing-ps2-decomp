/* @orig func_001127B0 0x001127B0 */
#include "ps2types.h"

/*
 * Addresses:
 * 0x1e0000 - 0x3fa8 = 0x001dc058 -> D_001DC058 (s32)
 * 0x200000 - 0x4580 = 0x001fba80 -> D_001FBA80 (struct / array)
 * 0x001fba80 + 0x24 = 0x001fbaa4
 * 0x200000 - 0x4500 = 0x001fbb00 -> D_001FBB00 (struct / array)
 * 0x001fbb00 + 0x14 = 0x001fbb14
 * 0x200000 - 0x2fc0 = 0x001fd040 -> D_001FD040
 */

extern s32 D_001DC058;
extern s32 D_001FBAA4;
extern u8 D_001FBA80[];
extern u8 D_001FBB00[];
extern u32 D_001FBB14;
extern u8 D_001FD040[];

extern s32 sceSifCallRpc(void *a0, s32 a1, s32 a2, void *a3, s32 t0, void *t1, s32 t2, s32 t3, s32);

/*
 * sceMcChangeThreadPriority
 * Changes the memory card thread priority if not already busy.
 */
s32 sceMcChangeThreadPriority(s32 priority) {
    s32 ret = D_001DC058;

    if (ret == 0) {
        if (*(s32 *)(D_001FBA80 + 0x24) == 0) {
            return -100;
        }

        *(s32 *)(D_001FBB00 + 0x14) = priority;
        ret = sceSifCallRpc(D_001FBA80, 0x14, 1, D_001FBB00, 0x30, D_001FD040, 4, 0, 0);
        if (ret == 0) {
            D_001DC058 = 0x14;
        }
    }

    return ret;
}
