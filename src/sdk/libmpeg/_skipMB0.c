/* @orig func_001045D8 0x001045D8 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern void _Error(void *ptr);

/*
 * Global variables at addresses referenced in function
 */
extern s32 D_001DBBF8[];   /* Base address for table at 0x001DBBF8 */
extern s32 D_001DB77C;     /* 0x001E0000 - 0x4884 = 0x001DB77C */
extern s32 D_001DB83C;     /* 0x001E0000 - 0x47C4 = 0x001DB83C */
extern s32 D_001DB7AC;     /* 0x001E0000 - 0x4854 = 0x001DB7AC */
extern u8 D_001E6030[];    /* 0x001E6030 passed to func_00107F20 */

/*
 * func_001045D8 (_skipMB0)
 *
 * Handles skip / state update logic for macroblocks / video playback.
 * Updates global flags, conditionally resets output buffers, adjusts
 * parameter states based on status flags, calls func_00107F20 if state is 1,
 * and clears the lowest bit of *arg3.
 */
s32 _skipMB0(s32 *arg0, s32 *arg1, s32 *arg2, u32 *arg3) {
    s32 state;
    s32 isState2;
    s32 index;
    s32 ret;

    /* 0x001DBBF8 + 0x280 = 0x001DBE78 */
    index = *(s32 *)((u8 *)D_001DBBF8 + 0x280);

    /* 0x00104608: mult $v1, $t0 -> index * 0x140 */
    /* 0x0010460C: sw $t3, -0x47c4($t1) -> D_001DB83C = 1 */
    D_001DB83C = 1;

    /* *(s32 *)((u8 *)D_001DBBF8 + index * 0x140 + 0x13C) = 1; */
    *(s32 *)((u8 *)D_001DBBF8 + (index * 0x140) + 0x13C) = 1;

    state = D_001DB77C;
    if (state == 2) {
        arg0[0] = 0;
        arg0[5] = 0;
        arg0[4] = 0;
        arg0[1] = 0;
    }

    if (D_001DB7AC == 3) {
        *arg1 = 2;
    } else {
        *arg1 = 1;
        isState2 = (D_001DB7AC == 2);
        arg2[0] = isState2;
        arg2[1] = isState2;
    }

    if (D_001DB77C == 1) {
        _Error(D_001E6030);
        ret = 0;
    } else {
        ret = 1;
    }

    *arg3 = *arg3 & ~1U;
    return ret;
}
