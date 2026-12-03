/* @orig func_0010F718 0x0010F718 */
#include "ps2types.h"

/*
 * scePadGetPortMax
 *
 * Calls func_0010C5C0 with a parameter block at D_001FA380 (initialized with 0xC)
 * and buffers. If the call succeeds (result >= 0), returns the u32 loaded from
 * D_001FA380 offset 0xC (D_001FA38C); otherwise returns 0.
 */
extern s32 sceSifCallRpc(void *a0, s32 a1, s32 a2, void *a3, s32 t0, void *t1, s32 t2, s32 t3, s32);

extern u32 D_001FA040;
extern u32 D_001FA380[];

u32 scePadGetPortMax(void) {
    D_001FA380[0] = 0xC;

    if (sceSifCallRpc(&D_001FA040, 1, 0, D_001FA380, 0x80, D_001FA380, 0x80, 0, 0) >= 0) {
        return D_001FA380[3];
    }

    return 0;
}
