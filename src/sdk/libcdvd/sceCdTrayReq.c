/* @orig func_00112088 0x00112088 */
#include "ps2types.h"

/*
 * External declarations
 */
extern s32 sceCd_scmd_lock_and_bind(s32 arg0);
extern s32 sceSifWriteBackDCache(void *arg0, s32 arg1);
extern s32 sceSifCallRpc(void *arg0, s32 arg1, s32 arg2, void *arg3, s32 arg4, void *arg5, s32 arg6, s32 arg7, s32);
extern s32 SignalSema(s32 arg0);

extern u32 D_001FBA20;
extern u8 D_001FB860[];
extern u32 D_001FB440[];
extern s32 D_001DBFFC;

/*
 * func_00112088 (sceCdTrayReq)
 * Requests a CD tray operation (e.g. open/close) and optionally retrieves status.
 */
s32 sceCdTrayReq(u32 mode, u32 *tray_status)
{
    if (sceCd_scmd_lock_and_bind(0x1a) == 0) {
        return -1;
    }

    D_001FBA20 = mode;
    sceSifWriteBackDCache(&D_001FBA20, 4);

    if (sceSifCallRpc(D_001FB860, 5, 0, &D_001FBA20, 4, D_001FB440, 8, 0, 0) < 0) {
        SignalSema(D_001DBFFC);
        return -1;
    }

    if (tray_status != NULL) {
        *tray_status = *(u32 *)((u32)&D_001FB440[1] | 0x20000000);
    }

    s32 result = *(s32 *)((u32)&D_001FB440[0] | 0x20000000);
    SignalSema(D_001DBFFC);
    return result;
}
