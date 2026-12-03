/* @orig func_001110F0 0x001110F0 */
#include "ps2types.h"

/*
 * func_001110F0 (sceCdSyncS):
 * Synchronizes with an ongoing CD/DVD operation.
 * If mode (a0) is non-zero, performs a non-blocking check via func_0010C7B0 (sceSifCheckStatRpc).
 * If mode is 0 (blocking), checks a flag at 0x001DBFE8, optionally calls func_0011A8C8,
 * and loops calling func_0010C7B0 followed by a sleep/yield via func_0010F8C0(0x78)
 * until the RPC call is complete, returning 0.
 */

extern s32 D_001DBFE8;
extern u32 D_001FB860;

extern s32 sceSifCheckStatRpc(void *client);
extern void sceCdDelayThread(s32 arg0);
extern void printf(void *arg0);

s32 sceCdSyncS(s32 mode) {
    if (mode == 0) {
        if (D_001DBFE8 > 0) {
            printf((void *)0x001E6890);
        }
        while (sceSifCheckStatRpc(&D_001FB860) != 0) {
            sceCdDelayThread(0x78);
        }
        return 0;
    }

    return sceSifCheckStatRpc(&D_001FB860);
}
