/* @orig func_001123E0 0x001123E0 */
#include "ps2types.h"

/*
 * sceCdStPause - Pause CD streaming playback/read.
 * Clears streaming flag D_001DC030, calls func_0011A8C8 if D_001DBFE8 > 0,
 * and issues CD stream command 7 via func_001124D0.
 */

extern s32 D_001DBFE8;
extern s32 D_001DC030;
extern u8 D_001E6A88[];
extern u8 D_001DC040[];

extern void printf(void *arg0);
extern void sceCdStream(s32 arg0, s32 arg1, s32 arg2, s32 arg3, void *arg4);

void sceCdStPause(void) {
    s32 status = D_001DBFE8;

    D_001DC030 = 0;
    if (status > 0) {
        printf(D_001E6A88);
    }
    sceCdStream(0, 0, 0, 7, D_001DC040);
}
