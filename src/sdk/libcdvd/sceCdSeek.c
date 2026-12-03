/* @orig func_00110D70 0x00110D70 */
#include "ps2types.h"

/*
 * sceCdSeek
 * Seeks to a given location (param_1 / lsn).
 * Checks drive status and command availability, initiates seek command,
 * and handles completion or rollback/error signalling.
 */

extern s32 sceCdNcmdDiskReady(void); /* func_00110428 */
extern s32 sceCd_ncmd_lock_and_bind(s32); /* func_001102B8 */
extern s32 sceSifWriteBackDCache(void *, s32); /* func_0010BCB0 */
extern s32 sceSifCallRpc(void *, s32, s32, void *, s32, s32, s32, void *, void *); /* func_0010C5C0 */
extern s32 SignalSema(s32); /* func_001093C0 */

extern u32 D_001FB410;
extern u32 D_001DC038;
extern u32 D_001DC004;
extern u32 D_001DBFF8;
extern u8 D_001FA700[];
extern void cd_callback(s32 *arg0); /* func_0010F968 */

s32 sceCdSeek(u32 lsn) {
    if (sceCdNcmdDiskReady() == 6) {
        return 0;
    }

    if (!sceCd_ncmd_lock_and_bind(9)) {
        return 0;
    }

    D_001FB410 = lsn;
    sceSifWriteBackDCache(&D_001FB410, 4);

    D_001DC038 = 4;
    D_001DC004 = 1;

    if (sceSifCallRpc(D_001FA700, 5, 1, &D_001FB410, 4, 0, 0, (void *)cd_callback, &D_001DC038) >= 0) {
        return 1;
    }

    D_001DC038 = 0;
    D_001DC004 = 0;
    SignalSema(D_001DBFF8);

    return 0;
}
