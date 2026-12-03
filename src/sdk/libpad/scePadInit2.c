/* @orig func_0010E780 0x0010E780 */
#include "ps2types.h"

/*
 * func_0010E780 (original: scePadInit2)
 *
 * Initializes pad data structures and calls func_0010C5C0 with a parameter block.
 * Returns the status word from D_001FA380 on success (>= 0), or 0 on error (< 0).
 */

extern s32 sceSifCallRpc(void *a0, s32 a1, s32 a2, void *a3, s32 t0, void *t1, s32 t2, s32 t3, s32);

extern u32 D_001FA040[];
extern u32 D_001FA090[];
extern u32 D_001FA380[];

u32 scePadInit2(void) {
    s32 i;
    u32 *ptr1;
    u32 *ptr2;
    s32 res;

    ptr1 = &D_001FA090[0];
    ptr2 = &D_001FA090[29];

    for (i = 3; i >= 0; i--) {
        ptr1[0] = 0;
        ptr1[1] = 0;
        ptr1[2] = 0;
        ptr2[0] = 0;
        ptr2[1] = 0;
        ptr2[2] = 0;
        ptr1 += 7;
        ptr2 += 7;
    }

    D_001FA380[0] = 0x10;
    D_001FA380[4] = 0;

    res = sceSifCallRpc(D_001FA040, 1, 0, D_001FA380, 0x80, D_001FA380, 0x80, 0, 0);
    if (res < 0) {
        return 0;
    }
    return D_001FA380[3];
}
