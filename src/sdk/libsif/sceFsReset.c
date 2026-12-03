/* @orig func_0010CEF8 0x0010CEF8 */
#include "ps2types.h"

/*
 * func_0010CEF8 (sceFsReset)
 *
 * Resets file system state: clears global flag/variable at 0x001DBF7C
 * and calls func_00119794(0x001F9D38, 0, 4).
 */

extern s32 D_001DBF7C;
extern void *D_001F9D38;
extern s32 memset(void *, s32, s32);

s32 sceFsReset(void) {
    D_001DBF7C = 0;
    memset(&D_001F9D38, 0, 4);
    return 0;
}
