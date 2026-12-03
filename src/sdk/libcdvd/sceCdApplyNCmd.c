/* @orig func_00111E88 0x00111E88 */
#include "ps2types.h"

/* Extern function declarations */
extern s32 SignalSema(s32 sema); /* func_001093C0 */
extern s32 WaitSema(s32 sema); /* func_001093E0 */
extern void sceSifWriteBackDCache(void *buf, s32 size); /* func_0010BCB0 */
extern void sceSifInitRpc(void); /* func_0010BD60 */
extern s32 sceSifBindRpc(void *arg0, u32 arg1, s32 arg2); /* func_0010C3F0 */
extern s32 sceSifCallRpc(void *arg0, s32 arg1, s32 arg2, void *arg3, s32 arg4, void *arg5, s32 arg6, s32 arg7, s32 arg8); /* func_0010C5C0 */
extern void sceCdSync(s32 arg0); /* func_00111050 */
extern void memcpy(void *dst, const void *src, s32 size); /* func_001195E0 */
extern void printf(const char *str); /* func_0011A8C8 */

/* Extern global declarations */
extern s32 D_001DBFE8;
extern s32 D_001DBFF0;
extern s32 D_001DBFF8;
extern s32 D_001DC014;
extern char D_001E69A8[];
extern char D_001E69B8[];
extern char D_001E69D0[];
extern char D_001E69E0[];
extern u8 D_001FA480[];
extern u8 D_001FA700[];
extern u8 D_001FB990[];

/*
 * func_00111E88 (sceCdApplyNCmd)
 * Sends a non-blocking command packet to the CD/DVD subsystem via SIF/RPC.
 */
s32 sceCdApplyNCmd(u32 cmd, const void *in, s32 in_size) {
    volatile s32 count;

    WaitSema(D_001DBFF8);
    D_001DBFF0 = 0xE;
    sceCdSync(0);

    if (D_001DBFE8 > 0) {
        printf(D_001E69A8);
    }

    sceSifInitRpc();

    if (D_001DC014 < 0) {
        while (1) {
            while (sceSifBindRpc(D_001FA700, 0x80000595, 0) < 0) {
                if (D_001DBFE8 > 0) {
                    printf(D_001E69B8);
                }
                for (count = 0x100000; count != -1; count--) {
                }
            }

            if (*(s32 *)(D_001FA700 + 0x24) != 0) {
                break;
            }

            for (count = 0x100000; count != -1; count--) {
            }
        }
        D_001DC014 = 0;
    }

    *(u16 *)(D_001FB990 + 0) = (u16)(cmd & 0xFF);
    *(u16 *)(D_001FB990 + 2) = (u16)in_size;

    memcpy(D_001FB990 + 4, in, in_size);

    if (D_001DBFE8 > 0) {
        printf(D_001E69D0);
    }

    sceSifWriteBackDCache(D_001FB990, 0x84);

    do {
    } while (sceSifCallRpc(D_001FA700, 0xC, 0, D_001FB990, 0x84, D_001FA480, 4, 0, 0) < 0);

    if (D_001DBFE8 > 0) {
        printf(D_001E69E0);
    }

    SignalSema(D_001DBFF8);

    return 1;
}
