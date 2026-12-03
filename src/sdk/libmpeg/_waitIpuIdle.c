/* @orig func_00104F48 0x00104F48 */
#include "ps2types.h"

extern void _dispatchMpegCbNodata(s32 arg0);
extern s32 D_001DB5E4;

#define IPU_CTRL (*(volatile u32 *)0x10002010)

/*
 * Waits for the IPU (Image Processing Unit) to become idle.
 * Polls IPU_CTRL until (IPU_CTRL & 0x80004000) != 0x80000000.
 * If waiting for > 5000 iterations (0x1389 == 5001), calls func_001076E8(D_001DB5E4)
 * and resets the counter.
 */
void _waitIpuIdle(void) {
    s32 count = 0;

    while ((IPU_CTRL & 0x80004000) == 0x80000000) {
        if (count >= 5001) {
            _dispatchMpegCbNodata(D_001DB5E4);
            count = 0;
        }
        count++;
    }
}
