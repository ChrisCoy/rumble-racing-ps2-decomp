/* @orig func_00112430 0x00112430 */
#include "ps2types.h"

/*
 * sceCdStResume / func_00112430
 * Resumes CD stream playback/reading if active, then triggers cd command/callback.
 */

extern s32 D_001DBFE8;
extern s32 D_001DC030;
extern u8 D_001DC040[];

extern s32 printf(u32);
extern s32 sceCdStream(s32, s32, s32, s32, ...);

void sceCdStResume(void) {
    D_001DC030 = 1;
    if (D_001DBFE8 > 0) {
        printf(0x001E6AA0);
    }
    sceCdStream(0, 0, 0, 8, D_001DC040);
}
