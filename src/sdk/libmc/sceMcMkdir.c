/* @orig func_001129B0 0x001129B0 */
#include "ps2types.h"

/*
 * func_001129B0 (sceMcMkdir)
 *
 * Calls func_001128C8 passing 0x40 in $a3 (forwarding $a0-$a2).
 * If the returned status is 0 (success), sets D_001DC058 to 0xB (11).
 * Returns the status code.
 */

extern s32 D_001DC058;
extern s32 sceMcOpen(s32 port, s32 slot, const char *dir, s32 cmd);

s32 sceMcMkdir(s32 port, s32 slot, const char *dir) {
    s32 ret = sceMcOpen(port, slot, dir, 0x40);

    if (ret == 0) {
        D_001DC058 = 0xb;
    }

    return ret;
}
