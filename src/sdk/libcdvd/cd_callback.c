/* @orig func_0010F968 0x0010F968 */
#include "ps2types.h"

/* Addresses calculated from MIPS offsets:
 * 0x1E0000 - 0x3FC8 = 0x001DC038
 * 0x1E0000 - 0x3FC4 = 0x001DC03C
 * 0x1E0000 - 0x3FF8 = 0x001DC008
 * 0x1E0000 - 0x3FFC = 0x001DC004
 * 0x1E0000 - 0x4008 = 0x001DBFF8
 * 0x1E0000 - 0x400C = 0x001DBFF4
 * 0x1E0000 - 0x3FCC = 0x001DC034
 * 0x1E0000 - 0x4000 = 0x001DC000
 */

extern s32 D_001DC038;
extern s32 D_001DC03C;
extern s32 D_001DC008;
extern s32 D_001DC004;
extern s32 D_001DBFF8;
extern s32 D_001DBFF4;
extern s32 D_001DC034;
extern s32 D_001DC000;

extern void iSignalSema(s32);

/* cd_callback: CD callback handler signaling completion semaphores */
void cd_callback(s32 *arg0) {
    D_001DC038 = *arg0;
    D_001DC03C = D_001DC038;

    if (D_001DC008 != 0 && D_001DC038 == 11) {
        D_001DC038 = 0;
        D_001DC004 = 0;
        return;
    }

    iSignalSema(D_001DBFF8);

    if (D_001DBFF4 != 0 && D_001DC034 != 0) {
        iSignalSema(D_001DC000);
    } else {
        D_001DC004 = 0;
    }

    D_001DC038 = 0;
}
