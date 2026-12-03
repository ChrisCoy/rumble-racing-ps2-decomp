/* @orig func_001124D0 0x001124D0 */
#include "ps2types.h"

/*
 * sceCdStream (0x001124D0)
 *
 * Initiates a streaming read operation from the CD/DVD drive.
 * Takes stream buffer/parameters, packs them into a command structure,
 * dispatches the command via the RPC/SIF mechanism, and releases the semaphore.
 */

/* Callee declarations */
extern s32 sceCd_ncmd_lock_and_bind(s32 arg0);
extern s32 printf(const char *arg0);
extern void sceSifWriteBackDCache(void *arg0, s32 size);
extern s32 sceSifCallRpc(void *arg0, s32 arg1, s32 arg2, void *arg3, s32 arg4, void *arg5, s32 arg6, s32 arg7, s32);
extern s32 SignalSema(s32 sema_id);

/* Global declarations */
extern s32 D_001DBFE8;
extern s32 D_001DBFF8;
extern u8 D_001FA480[];
extern u8 D_001FA700[];
extern u8 D_001FBA30[];
extern char D_001E6858[];
extern char D_001E6AD0[];
extern char D_001E6AE8[];

s32 sceCdStream(u32 arg0, u32 arg1, u32 arg2, u32 arg3, const u8 *arg4)
{
    if (sceCd_ncmd_lock_and_bind(0xF) == 0) {
        return 0;
    }

    if (D_001DBFE8 > 0) {
        printf(D_001E6AD0);
    }

    *(u32 *)&D_001FBA30[0] = arg0;
    *(u32 *)&D_001FBA30[4] = arg1;
    *(u32 *)&D_001FBA30[8] = arg2;
    *(u32 *)&D_001FBA30[12] = arg3;

    if (arg4 != NULL) {
        D_001FBA30[16] = arg4[0];
        D_001FBA30[17] = arg4[1];
        D_001FBA30[18] = arg4[2];
    }

    if (D_001DBFE8 > 0) {
        printf(D_001E6AE8);
    }

    sceSifWriteBackDCache(D_001FBA30, 0x14);

    if (sceSifCallRpc(D_001FA700, 9, 0, D_001FBA30, 0x14, D_001FA480, 4, 0, 0) < 0) {
        SignalSema(D_001DBFF8);
        return 0;
    }

    if (D_001DBFE8 > 0) {
        printf(D_001E6858);
    }

    u32 result = *(volatile u32 *)((u32)D_001FA480 | 0x20000000);
    SignalSema(D_001DBFF8);

    return result;
}
