/* @orig func_001115B8 0x001115B8 */
#include "ps2types.h"

/*
 * Target: func_001115B8 (sceCdDiskReady)
 *
 * Checks if the CD/DVD drive is ready for commands. Polls the driver
 * semaphore, waits for any pending internal operations or sub-CPU ready
 * state if uninitialized, dispatches the disk-ready command packet,
 * and reads the result status from uncached memory.
 */

/* External functions */
extern s32  SignalSema(s32 sema); /* func_001093C0 */
extern s32  PollSema(s32 sema); /* func_001093F0 */
extern void sceSifWriteBackDCache(void *buf, s32 size); /* func_0010BCB0 */
extern void sceSifInitRpc(void); /* func_0010BD60 */
extern s32  sceSifBindRpc(void *packet, u32 cmd, s32 arg2); /* func_0010C3F0 */
extern s32  sceSifCallRpc(void *cmd_pkt, s32 arg1, s32 arg2, void *send_buf, s32 send_sz, void *recv_buf, s32 recv_sz, s32 arg7, s32); /* func_0010C5C0 */
extern void cmd_sem_init(void); /* func_0010FC58 */
extern s32  sceCdSyncS(s32 arg0); /* func_001110F0 */
extern void printf(void *str); /* func_0011A8C8 */

/* External data */
extern s32 D_001DBFE8;
extern s32 D_001DBFFC;
extern s32 D_001DC020;
extern u8  D_001E6910[];
extern u8  D_001E6920[];
extern u8  D_001E6940[];
extern u8  D_001FB440[];
extern u8  D_001FB8B0[];
extern s32 D_001FB960;

s32 sceCdDiskReady(s32 mode) {
    volatile s32 count;

    if (D_001DBFE8 > 0) {
        printf(D_001E6910);
    }

    cmd_sem_init();

    if (PollSema(D_001DBFFC) != D_001DBFFC) {
        return 6;
    }

    if (sceCdSyncS(1) == 0) {
        sceSifInitRpc();

        if (D_001DC020 < 0) {
            while (1) {
                while (sceSifBindRpc(D_001FB8B0, 0x8000059A, 0) < 0) {
                    if (D_001DBFE8 > 0) {
                        printf(D_001E6920);
                    }
                    for (count = 0x100000; count != -1; count--) {
                    }
                }

                if (*(s32 *)&D_001FB8B0[0x24] != 0) {
                    break;
                }

                for (count = 0x100000; count != -1; count--) {
                }
            }
            D_001DC020 = 0;
        }

        D_001FB960 = mode;
        sceSifWriteBackDCache(&D_001FB960, 4);

        if (sceSifCallRpc(D_001FB8B0, 0, 0, &D_001FB960, 4, D_001FB440, 4, 0, 0) >= 0) {
            if (D_001DBFE8 > 0) {
                printf(D_001E6940);
            }
            SignalSema(D_001DBFFC);
            return *(volatile s32 *)((u32)D_001FB440 | 0x20000000);
        }
    }

    SignalSema(D_001DBFFC);

    if (mode == 8) {
        return -1;
    }

    return 6;
}
