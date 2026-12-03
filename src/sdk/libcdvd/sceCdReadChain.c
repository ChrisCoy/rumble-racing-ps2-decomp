/* @orig func_001104F0 0x001104F0 */
#include "ps2types.h"

extern s32 sceCdNcmdDiskReady(void); /* func_00110428 */
extern s32 sceCd_ncmd_lock_and_bind(s32 a0); /* func_001102B8 */
extern void printf(const char *fmt, ...); /* func_0011A8C8 */
extern void sceSifWriteBackDCache(u32 addr, s32 size); /* func_0010BCB0 */
extern s32 sceSifCallRpc(void *cd, u32 fno, u32 mode, void *send, s32 ssize,
                         void *recv, s32 rsize, void *end_func, u64 end_para);
extern void SignalSema(s32 sid); /* func_001093C0 */
extern void cd_callback(s32 *arg0); /* func_0010F968 */

extern s32 D_001DBFE8;
extern s32 D_001DBFF8;
extern s32 D_001DC004;
extern s32 D_001DC038;
extern char D_001E67E0[];
extern char D_001E67F8[];
extern char D_001E6810[];
extern char D_001E6840[];
extern char D_001E6858[];
extern u8 D_001FA700[];
extern u32 D_001FA880[];
extern u32 D_001FABC0;

s32 sceCdReadChain(const u32 *chain, const u8 *mode) {
    s32 n, count, sec_size, i;

    if (sceCdNcmdDiskReady() == 6) {
        return 0;
    }
    if (sceCd_ncmd_lock_and_bind(3) == 0) {
        return 0;
    }
    if (D_001DBFE8 > 0) {
        printf(D_001E67E0);
    }

    n = 0;
    while (n < 192 && chain[n] != 0xFFFFFFFFu) {
        D_001FA880[n] = chain[n];
        n++;
    }

    count = (n / 3) * 3;
    D_001FA880[count + 0] = 0xFFFFFFFFu;
    D_001FA880[count + 1] = 0xFFFFFFFFu;
    D_001FA880[count + 2] = 0xFFFFFFFFu;

    ((u8 *)D_001FA880)[780] = mode[0];
    ((u8 *)D_001FA880)[781] = mode[1];
    ((u8 *)D_001FA880)[782] = mode[2];
    *(u32 *)((u8 *)D_001FA880 + 784) = (u32)&D_001FABC0;

    if (mode[2] == 1) {
        sec_size = 2328;
    } else if (mode[2] < 2) {
        sec_size = 2048;
    } else if (mode[2] == 2) {
        sec_size = 2340;
    } else {
        sec_size = 0;
    }

    D_001FABC0 = 0;
    if (D_001DBFE8 > 0) {
        printf(D_001E67F8);
    }

    for (i = 1; i < count; i += 3) {
        u32 addr = D_001FA880[i + 1];
        if ((addr & 1u) == 0) {
            s32 bytes = (s32)D_001FA880[i] * sec_size;
            if (D_001DBFE8 > 0) {
                printf(D_001E6810, addr, bytes);
            }
            sceSifWriteBackDCache(addr, bytes);
        }
    }

    sceSifWriteBackDCache((u32)D_001FA880, 24);
    sceSifWriteBackDCache((u32)&D_001FABC0, 4);

    if (D_001DBFE8 > 0) {
        printf(D_001E6840);
    }

    D_001DC038 = 1;
    D_001DC004 = 1;
    if (sceSifCallRpc(D_001FA700, 15, 1, D_001FA880, 788,
                      NULL, 0, (void *)&cd_callback, (u64)(u32)&D_001DC038) < 0) {
        D_001DC038 = 0;
        D_001DC004 = 0;
        SignalSema(D_001DBFF8);
        return 0;
    }

    if (D_001DBFE8 > 0) {
        printf(D_001E6858);
    }
    return 1;
}
