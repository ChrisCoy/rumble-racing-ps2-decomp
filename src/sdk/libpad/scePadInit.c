/* @orig func_0010E640 0x0010E640 */
#include "ps2types.h"

/*
 * scePadInit (func_0010E640)
 *
 * Initializes the gamepad library / RPC interface, performs wait loops
 * until remote status flags become non-zero, checks the library version/status,
 * prints diagnostic messages if mismatched, and calls func_0010E780 or returns 0.
 */

extern s32 sceSifBindRpc(void *arg0, u32 arg1, s32 arg2); /* func_0010C3F0 */
extern s32 scePadInit2(void); /* func_0010E780 */
extern s32 scePadGetModVersion(void); /* func_0010F7E8 */
extern s32 printf(const char *fmt, ...); /* func_0011A8C8 */

extern s32 D_001DBFA0;
extern s32 D_001DBFA4;
extern u8 D_001FA040[];
extern char D_001E65D8[];
extern char D_001E6600[];

s32 scePadInit(s32 arg0) {
    volatile s32 i;
    s32 status;
    s32 major;

    D_001DBFA0 = 1;

    while (1) {
        sceSifBindRpc(&D_001FA040[0], 0x80000100, 0);
        if (*(volatile s32 *)&D_001FA040[0x24] != 0) {
            break;
        }
        for (i = 0x10000; i != -1; i--) {
        }
    }

    while (1) {
        sceSifBindRpc(&D_001FA040[0x28], 0x80000101, 0);
        if (*(volatile s32 *)&D_001FA040[0x4C] != 0) {
            break;
        }
        for (i = 0x10000; i != -1; i--) {
        }
    }

    status = scePadGetModVersion();
    major = status >> 8;
    if (major == 4) {
        return scePadInit2();
    }

    if (D_001DBFA4 != 0) {
        printf(D_001E65D8);
        printf(D_001E6600, 4, 0, major, status & 0xFF);
    }

    return 0;
}
