/* @orig func_00111CD0 0x00111CD0 */
#include "ps2types.h"

/* Extern declarations */
extern s32 sceCd_scmd_lock_and_bind(s32 cmd);
extern void sceSifWriteBackDCache(void *addr, s32 size);
extern s32 sceSifCallRpc(void *cmd_buf, s32 cmd, s32 arg2, void *send_buf, s32 send_size, void *recv_buf, s32 recv_size, s32 arg7, s32);
extern s32 SignalSema(s32 sema_id);

extern s32 D_001FB980;
extern u8 D_001FB860[];
extern s32 D_001FB440;
extern s32 D_001DBFFC;

/*
 * func_00111CD0 (sceCdChangeThreadPriority)
 * Changes the priority of the CDVD drive thread.
 * Sends command 0x23 to the IOP via Sif/CDVD RPC.
 */
s32 sceCdChangeThreadPriority(s32 priority) {
    if (sceCd_scmd_lock_and_bind(0x23) == 0) {
        return -1;
    }

    D_001FB980 = priority;
    sceSifWriteBackDCache(&D_001FB980, 4);

    if (sceSifCallRpc(D_001FB860, 0x23, 0, &D_001FB980, 4, &D_001FB440, 4, 0, 0) < 0) {
        SignalSema(D_001DBFFC);
        return -1;
    }

    /* Read result from uncached memory (0x20000000 | address) */
    s32 result = *(volatile s32 *)((u32)&D_001FB440 | 0x20000000);
    SignalSema(D_001DBFFC);
    return result;
}
