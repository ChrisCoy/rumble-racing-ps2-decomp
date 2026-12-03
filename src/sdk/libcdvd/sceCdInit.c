/* @orig func_001112D0 0x001112D0 */
#include "ps2types.h"

extern s32 sceCdSyncS(s32 a0); /* func_001110F0 */
extern void sceSifInitRpc(void); /* func_0010BD60 */
extern s32 GetThreadId(void); /* func_00109290 */
extern s32 sceSifBindRpc(void *cd, u32 sid, u32 mode); /* func_0010C3F0 */
extern void printf(const char *fmt, ...); /* func_0011A8C8 */
extern void sceSifWriteBackDCache(u32 addr, s32 size); /* func_0010BCB0 */
extern s32 sceSifCallRpc(void *cd, u32 fno, u32 mode, void *send, s32 ssize,
                         void *recv, s32 rsize, void *end_func, u64 end_para);
extern void cdvd_exit(void); /* func_0010FCF0 */
extern void cmd_sem_init(void); /* func_0010FC58 */
extern void PowerOffCB(void); /* func_0010FE80 */

extern s32 D_001DBFE8;
extern s32 D_001DBFF8;
extern s32 D_001DBFFC;
extern s32 D_001DC000;
extern s32 D_001DC008;
extern s32 D_001DC00C;
extern s32 D_001DC010;
extern s32 D_001DC014;
extern s32 D_001DC018;
extern s32 D_001DC01C;
extern s32 D_001DC020;
extern s32 D_001DC024;
extern s32 D_001DC028;
extern s32 D_001DC02C;
extern char D_001E68E0[];
extern char D_001E6900[];
extern s32 D_001FA400;
extern u8 D_001FB440[];
extern u8 D_001FB888[];
extern s32 D_001FB950;

s32 sceCdInit(s32 mode) {
    s32 ret_val;
    volatile s32 delay;

    if (sceCdSyncS(1) != 0) {
        return 0;
    }

    sceSifInitRpc();
    D_001FA400 = GetThreadId();
    D_001DC00C = -1;
    D_001DC008 = 1;
    D_001DC010 = -1;
    D_001DC014 = -1;
    D_001DC018 = -1;
    D_001DC01C = -1;
    D_001DC020 = -1;
    D_001DC024 = -1;
    D_001DC02C += 1;
    D_001DC028 = -1;

    for (;;) {
        s32 r = sceSifBindRpc(D_001FB888, 0x80000592u, 0);
        if (r < 0) {
            if (D_001DBFE8 > 0) {
                printf(D_001E68E0, r, D_001DC02C);
            }
            for (delay = 0x100000; delay != -1; delay--) {
            }
            continue;
        }
        if (*(u32 *)(D_001FB888 + 36) != 0) {
            break;
        }
        for (delay = 0x100000; delay != -1; delay--) {
        }
    }

    D_001FB950 = mode;
    D_001DC028 = 0;
    sceSifWriteBackDCache((u32)&D_001FB950, 4);

    if (sceSifCallRpc(D_001FB888, 0, 0, &D_001FB950, 4,
                      D_001FB440, 16, NULL, 0) < 0) {
        D_001DC008 = 0;
        return 0;
    }

    {
        volatile s32 *unc = (volatile s32 *)((u32)D_001FB440 | 0x20000000u);
        s32 a2 = unc[3];
        s32 a1 = unc[1];
        s32 a0 = unc[2];
        ret_val = 1;
        if (a2 == 255) {
            /* keep ret_val = 1 */
        } else if (a2 == 254) {
            D_001DBFE8 = 1;
        } else {
            if ((a1 / 256) < 2 || (a0 / 256) < 2) {
                ret_val = 2;
            }
        }
    }

    D_001DC008 = 0;

    if (mode == 5) {
        if (D_001DBFE8 > 0) {
            printf(D_001E6900);
        }
        cdvd_exit();
        D_001DBFF8 = -1;
        D_001DBFFC = -1;
        D_001DC000 = -1;
        return ret_val;
    }

    cmd_sem_init();
    PowerOffCB();
    return ret_val;
}
