/* @orig func_00111160 0x00111160 */
#include "ps2types.h"

/* Extern declarations for callees */
extern void cmd_sem_init(void);
extern s32 PollSema(s32 sema);
extern void printf(const char *fmt, ...);
extern void ReferThreadStatus(s32 threadId, void *status);
extern s32 sceCdSyncS(s32 arg0);
extern void SignalSema(s32 sema);
extern void sceSifInitRpc(void);
extern s32 sceSifBindRpc(void *arg0, u32 arg1, s32 arg2);

/* Extern declarations for globals */
extern s32 D_001DBFFC; /* Semaphore ID */
extern s32 D_001DBFE8; /* Debug / log verbosity flag */
extern s32 D_001DBFEC; /* Thread / context parameter */
extern s32 D_001FA400; /* Thread ID */
extern u8  D_001FA408[]; /* Thread status buffer */
extern s32 D_001DC01C; /* State / completion flag */
extern u8  D_001FB860[]; /* Buffer / struct passed to func_0010C3F0 */
extern char D_001E68A0[]; /* Format / log string */
extern char D_001E68C8[]; /* Format / log string */

/**
 * func_00111160 - Attempts to acquire a semaphore, check thread status, and
 * wait for a hardware/subsystem event or state change with busy-wait loops.
 */
s32 sceCd_scmd_lock_and_bind(s32 param_1) {
    s32 pollRes;

    cmd_sem_init();
    pollRes = PollSema(D_001DBFFC);

    if (D_001DBFFC != pollRes) {
        if (D_001DBFE8 > 0) {
            printf(D_001E68A0, param_1, D_001DBFEC);
        }
        return 0;
    }

    D_001DBFEC = param_1;
    ReferThreadStatus(D_001FA400, D_001FA408);

    if (sceCdSyncS(1) != 0) {
        SignalSema(D_001DBFFC);
        return 0;
    }

    sceSifInitRpc();

    if (D_001DC01C >= 0) {
        return 1;
    }

    while (1) {
        volatile s32 i;
        s32 res;

        res = sceSifBindRpc(D_001FB860, 0x80000593, 0);
        if (res < 0) {
            if (D_001DBFE8 > 0) {
                printf(D_001E68C8);
            }
            for (i = 0x100000 - 1; i != -1; i--) {
                /* busy wait delay */
            }
        } else {
            /* Check 0x24(s0) -> offset 0x24 into D_001FB860 */
            if (*(volatile s32 *)(D_001FB860 + 0x24) != 0) {
                break;
            }
            for (i = 0x100000 - 1; i != -1; i--) {
                /* busy wait delay */
            }
        }
    }

    D_001DC01C = 0;
    return 1;
}
