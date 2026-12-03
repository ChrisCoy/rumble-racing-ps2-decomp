/* @orig func_00111050 0x00111050 */
#include "ps2types.h"

/*
 * Original name: sceCdSync
 * Synchronizes with CD/DVD operations.
 * mode (param_1): 0 = blocking wait until completion, non-zero = non-blocking poll.
 * Returns 0 if ready/completed, 1 if busy.
 */

/* Address-named globals and structures */
extern s32 D_001DBFE8;
extern s32 D_001DC004;
extern u8 D_001E6880[];
extern u32 D_001FA700;

/* Callee prototypes */
extern s32 sceSifCheckStatRpc(void *client);
extern void sceCdDelayThread(s32 arg);
extern void printf(void *arg);

s32 sceCdSync(s32 mode) {
    if (mode == 0) {
        if (D_001DBFE8 > 0) {
            printf(D_001E6880);
        }

        while (D_001DC004 != 0 || sceSifCheckStatRpc(&D_001FA700) != 0) {
            sceCdDelayThread(0x3c);
        }

        return 0;
    }

    if (D_001DC004 != 0) {
        return 1;
    }

    if (sceSifCheckStatRpc(&D_001FA700) != 0) {
        return 1;
    }

    return 0;
}
