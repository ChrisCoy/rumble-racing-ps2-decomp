/* @orig func_0010FFC8 0x0010FFC8 */
#include "ps2types.h"

/*
 * sceCdSearchFile (0x0010FFC8)
 * Searches for a file on the CD/DVD filesystem and populates file record metadata.
 */
s32 sceCdSearchFile(void *file, const char *name) {
    extern s32 cmd_sem_init(void); /* func_0010FC58 */
    extern s32 PollSema(s32 sema); /* func_001093F0 */
    extern s32 SignalSema(s32 sema); /* func_001093C0 */
    extern s32 ReferThreadStatus(u32 thread_id, void *status); /* func_001092A0 */
    extern s32 sceCdSync(s32 mode); /* func_00111050 */
    extern void sceSifInitRpc(void); /* func_0010BD60 */
    extern s32 sceSifBindRpc(void *cmd, u32 subcmd, s32 flag); /* func_0010C3F0 */
    extern s32 sceSifWriteBackDCache(void *buf, s32 size); /* func_0010BCB0 */
    extern s32 sceSifCallRpc(void *cmd, s32 a1, s32 a2, void *buf, s32 size, void *out, s32 out_size, s32 a7, s32 a8); /* func_0010C5C0 */
    extern s32 printf(const char *fmt, ...); /* func_0011A8C8 */

    extern s32 D_001DBFF8;
    extern s32 D_001DBFF0;
    extern s32 D_001DBFE8;
    extern s32 D_001DC010;
    extern u32 D_001FA400;
    extern u8 D_001FA408[];
    extern u8 D_001FA580[];
    extern u8 D_001FA6C0[];
    extern u8 D_001FA728[];

    s32 res;
    s32 i;
    s32 len;
    u64 *dst;
    const u64 *src;

    cmd_sem_init();

    if (PollSema(D_001DBFF8) != D_001DBFF8) {
        return 0;
    }

    D_001DBFF0 = 1;
    ReferThreadStatus(D_001FA400, D_001FA408);

    if (sceCdSync(1) != 0) {
        SignalSema(D_001DBFF8);
        return 0;
    }

    sceSifInitRpc();

    if (D_001DC010 < 0) {
        while (1) {
            while (sceSifBindRpc(D_001FA728, 0x80000597, 0) < 0) {
                if (D_001DBFE8 > 0) {
                    printf((const char *)0x001E6730);
                }
                for (i = 0x100000; i != -1; i--) {
                }
            }

            if (*(s32 *)&D_001FA728[0x24] != 0) {
                break;
            }

            for (i = 0x100000; i != -1; i--) {
            }
        }
        D_001DC010 = 0;
    }

    D_001FA580[0x20] = (u8)name[0];
    len = 0;
    if (name[0] != '\0') {
        for (len = 1; len < 0x100; len++) {
            u8 c = (u8)name[len];
            D_001FA580[0x20 + len] = c;
            if (c == '\0') {
                break;
            }
        }
    }

    if (len == 0x100) {
        D_001FA580[0x11F] = 0;
    }

    *(u32 *)&D_001FA580[0x120] = (u32)D_001FA580;

    if (D_001DBFE8 > 0) {
        printf((const char *)0x001E6750, &D_001FA580[0x20]);
    }

    sceSifWriteBackDCache(D_001FA580, 0x124);

    res = sceSifCallRpc(D_001FA728, 0, 0, D_001FA580, 0x124, D_001FA6C0, 4, 0, 0);
    if (res >= 0) {
        src = (const u64 *)((u32)D_001FA580 | 0x20000000);
        dst = (u64 *)file;

        dst[0] = src[0];
        dst[1] = src[1];
        dst[2] = src[2];
        dst[3] = src[3];

        if (D_001DBFE8 > 0) {
            printf((const char *)0x001E6768, (u8 *)file + 8);
        }
        if (D_001DBFE8 > 0) {
            printf((const char *)0x001E6778, *(u32 *)((u8 *)file + 4));
        }
        if (D_001DBFE8 > 0) {
            printf((const char *)0x001E6788, *(u32 *)file);
        }

        res = *(s32 *)((u32)D_001FA6C0 | 0x20000000);
        SignalSema(D_001DBFF8);
        return res;
    }

    SignalSema(D_001DBFF8);
    return 0;
}
