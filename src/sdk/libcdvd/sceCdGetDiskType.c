/* @orig func_00111868 0x00111868 */
#include "ps2types.h"

/*
 * sceCdGetDiskType:
 * Obtains the disc type by calling the underlying Sif/RPC command.
 * Locks the semaphore/resource via func_00111160(1), sends command to IOP,
 * releases the semaphore via func_001093C0(D_001DBFFC), and returns the disc type.
 */

extern s32 sceCd_scmd_lock_and_bind(s32 mode);
extern s32 sceSifCallRpc(void *param1, s32 param2, s32 param3, s32 param4, s32 param5, void *param6, s32 param7, s32 param8, s32);
extern s32 SignalSema(s32 sema);

extern s32 D_001DBFFC;
extern u8 D_001FB860[];

u32 sceCdGetDiskType(void) {
    u8 *buf;

    if (sceCd_scmd_lock_and_bind(1) == 0) {
        return 0;
    }

    /* 0x00200000 - 0x4BC0 = 0x001FB440 */
    buf = (u8 *)0x001FB440;

    if (sceSifCallRpc(D_001FB860, 3, 0, 0, 0, buf, 4, 0, 0) < 0) {
        SignalSema(D_001DBFFC);
        return 0;
    }

    SignalSema(D_001DBFFC);
    return *(volatile u32 *)((u32)buf | 0x20000000);
}
