/* @orig func_00110E40 0x00110E40 */
#include "ps2types.h"

/*
 * Original name: sceCdStandby
 * Target address: 0x00110E40
 *
 * Checks drive state, acquires lock/semaphore, sets state flags, issues
 * an internal command (0x10C5C0) with parameters, and releases semaphore on failure.
 */

extern s32 sceCdNcmdDiskReady(void); /* func_00110428 */
extern s32 sceCd_ncmd_lock_and_bind(s32); /* func_001102B8 */
extern s32 sceSifCallRpc(void *, s32, s32, s32, s32, s32, s32, void *, void *); /* func_0010C5C0 */
extern s32 SignalSema(s32); /* func_001093C0 */
extern void cd_callback(s32 *arg0); /* func_0010F968 */

extern s32 D_001DC038;
extern s32 D_001DC004;
extern s32 D_001DBFF8;
extern u8 D_001FA700[];

s32 sceCdStandby(void) {
    if (sceCdNcmdDiskReady() == 6) {
        return 0;
    }

    if (sceCd_ncmd_lock_and_bind(10) == 0) {
        return 0;
    }

    D_001DC038 = 5;
    D_001DC004 = 1;

    if (sceSifCallRpc(D_001FA700, 6, 1, 0, 0, 0, 0, (void *)cd_callback, (void *)&D_001DC038) >= 0) {
        return 1;
    }

    D_001DC038 = 0;
    D_001DC004 = 0;
    SignalSema(D_001DBFF8);

    return 0;
}
