/* @orig func_00112170 0x00112170 */
#include "ps2types.h"

/*
 * func_00112170 (sceCdStInit)
 * Initializes CD stream subsystem state and calls func_001124D0 with
 * mode 5 and the stream-mode descriptor at D_001DC040.
 */

extern s32 D_001DC030;
extern u8 D_001DC040[];
extern s32 sceCdStream(u32 arg0, u32 arg1, u32 arg2, u32 arg3, const u8 *arg4); /* func_001124D0 */

s32 sceCdStInit(u32 a0, u32 a1, u32 a2) {
    D_001DC030 = 0;
    return sceCdStream(a0, a1, a2, 5, D_001DC040);
}
