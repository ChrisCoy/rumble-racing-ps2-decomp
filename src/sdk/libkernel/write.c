/* @orig func_001098C0 0x001098C0 */
#include "ps2types.h"

/*
 * Original name: write
 * Address: 0x001098C0
 * Writes data to stdout/stderr (fd == 1 or 2). Initializes the output device
 * if not already initialized. Returns bytes written or -1 on failure.
 */

extern s32 D_001DBF60;
extern s32 sceTtyInit(const void *buf);
extern s32 sceTtyWrite(const void *buf, s32 count);

s32 write(s32 fd, const void *buf, s32 count) {
    if ((u32)(fd - 1) < 2) {
        if (D_001DBF60 == 0) {
            if (sceTtyInit(buf) == 0) {
                return -1;
            }
            D_001DBF60 = 1;
        }
        return sceTtyWrite(buf, count);
    }
    return -1;
}
