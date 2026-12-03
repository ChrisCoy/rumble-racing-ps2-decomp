/* @orig func_001102B8 0x001102B8 */
#include "ps2types.h"

/* Forward declarations */
extern s32 ReferThreadStatus(u32, void *); /* func_001092A0 */
extern s32 SignalSema(s32); /* func_001093C0 */
extern s32 PollSema(s32); /* func_001093F0 */
extern void sceSifInitRpc(void); /* func_0010BD60 */
extern s32 sceSifBindRpc(void *, s32, s32); /* func_0010C3F0 */
extern void cmd_sem_init(void); /* func_0010FC58 */
extern s32 sceCdSync(s32); /* func_00111050 */
extern void printf(const char *, ...); /* func_0011A8C8 */

/* External data references */
extern s32 D_001DBFE8;
extern s32 D_001DBFF0;
extern s32 D_001DBFF8;
extern s32 D_001DC014;
extern u32 D_001FA400;
extern u8 D_001FA408[];
extern u8 D_001FA700[];
extern const char D_001E67A0[];
extern const char D_001E67C8[];

/**
 * func_001102B8 - Thread/semaphore synchronization and device status check
 *
 * Polls a semaphore, checks thread status, and enters a busy-wait loop
 * polling device status at 0x001FA700 until it is ready or an error occurs.
 */
s32 sceCd_ncmd_lock_and_bind(s32 arg0) {
    s32 semaResult;
    volatile s32 delay;

    cmd_sem_init();

    semaResult = PollSema(D_001DBFF8);
    if (D_001DBFF8 != semaResult) {
        if (D_001DBFE8 > 0) {
            printf(D_001E67A0, arg0, D_001DBFF0);
        }
        return 0;
    }

    D_001DBFF0 = arg0;
    ReferThreadStatus(D_001FA400, D_001FA408);

    if (sceCdSync(1) != 0) {
        SignalSema(D_001DBFF8);
        return 0;
    }

    sceSifInitRpc();

    if (D_001DC014 >= 0) {
        return 1;
    }

    while (1) {
        while (sceSifBindRpc(D_001FA700, (s32)0x80000595, 0) < 0) {
            if (D_001DBFE8 > 0) {
                printf(D_001E67C8);
            }
            for (delay = 0x100000 - 1; delay != -1; delay--) {
                /* Busy-wait loop */
            }
        }

        if (*(volatile s32 *)&D_001FA700[0x24] != 0) {
            break;
        }

        for (delay = 0x100000 - 1; delay != -1; delay--) {
            /* Busy-wait loop */
        }
    }

    D_001DC014 = 0;
    return 1;
}
