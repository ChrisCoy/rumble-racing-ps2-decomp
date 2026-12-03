/* @orig func_00108C70 0x00108C70 */
#include "ps2types.h"

#define IPU_CTRL (*(volatile s32 *)0x10002010)

/*
 * func_00108C70 (sceIpuSync)
 *
 * Synchronizes with IPU based on mode parameter (a0):
 * - mode 0: busy-waits until IPU_CTRL is non-negative (bit 31 cleared / not busy), returns 0.
 * - mode 1: checks IPU_CTRL busy bit, returns (IPU_CTRL >> 31) & 1.
 * - other: returns 0.
 */
s32 sceIpuSync(s32 mode) {
    s32 res;

    if (mode == 0) {
        while (IPU_CTRL < 0) {
            ;
        }
        res = 0;
    } else {
        res = 0;
        if (mode == 1) {
            res = (u32)IPU_CTRL >> 31;
        }
    }

    return res;
}
