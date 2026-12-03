/* @orig func_00110AE0 0x00110AE0 */
#include "ps2types.h"

/*
 * func_00110AE0 (sceCdGetToc)
 * Reads the disc TOC into the provided buffer using CDVD RPC / low-level calls.
 */

/* Forward declarations of external functions */
extern s32 sceCd_ncmd_lock_and_bind(s32);
extern void sceSifWriteBackDCache(void *, s32);
extern s32 sceSifCallRpc(void *, s32, s32, void *, s32, void *, s32, s32, s32);
extern void SignalSema(s32);

/* External data references */
extern u8 D_001FAC00[];
extern u8 *D_001FABD0;
extern s32 D_001DC038;
extern u8 D_001FA700[];
extern u32 D_001FA480[];
extern s32 D_001DBFF8;

s32 sceCdGetToc(u8 *toc_buf) {
    u32 ret_val;
    s32 rpc_res;
    u8 *src;
    u8 *dst;

    if (sceCd_ncmd_lock_and_bind(8) == 0) {
        return 0;
    }

    D_001FABD0 = (u8 *)0x001FAC00;
    sceSifWriteBackDCache((void *)0x001FAC00, 0x810);
    sceSifWriteBackDCache((void *)0x001FABD0, 0xC);

    D_001DC038 = 3;
    rpc_res = sceSifCallRpc((void *)0x001FA700, 4, 0, (void *)0x001FABD0, 0xC, (void *)0x001FA480, 8, 0, 0);

    if (rpc_res >= 0) {
        D_001DC038 = 0;
        if (D_001FA480[1] == 0) {
            ret_val = D_001FA480[0];
            src = (u8 *)0x201FAC00;
            dst = toc_buf;

            if (((u32)src | (u32)dst) & 7) {
                do {
                    u64 w0 = *(u64 *)src;
                    u64 w1 = *(u64 *)(src + 8);
                    u64 w2 = *(u64 *)(src + 16);
                    u64 w3 = *(u64 *)(src + 24);
                    *(u64 *)dst = w0;
                    *(u64 *)(dst + 8) = w1;
                    *(u64 *)(dst + 16) = w2;
                    *(u64 *)(dst + 24) = w3;
                    src += 0x20;
                    dst += 0x20;
                } while (src != (u8 *)0x201FB000);
            } else {
                do {
                    u64 w0 = *(u64 *)src;
                    u64 w1 = *(u64 *)(src + 8);
                    u64 w2 = *(u64 *)(src + 16);
                    u64 w3 = *(u64 *)(src + 24);
                    *(u64 *)dst = w0;
                    *(u64 *)(dst + 8) = w1;
                    *(u64 *)(dst + 16) = w2;
                    *(u64 *)(dst + 24) = w3;
                    src += 0x20;
                    dst += 0x20;
                } while (src != (u8 *)0x201FB000);
            }
        } else {
            src = (u8 *)0x201FAC00;
            dst = toc_buf;

            if (((u32)src | (u32)dst) & 7) {
                do {
                    u64 w0 = *(u64 *)src;
                    u64 w1 = *(u64 *)(src + 8);
                    u64 w2 = *(u64 *)(src + 16);
                    u64 w3 = *(u64 *)(src + 24);
                    *(u64 *)dst = w0;
                    *(u64 *)(dst + 8) = w1;
                    *(u64 *)(dst + 16) = w2;
                    *(u64 *)(dst + 24) = w3;
                    src += 0x20;
                    dst += 0x20;
                } while (src != (u8 *)0x201FB400);
            } else {
                do {
                    u64 w0 = *(u64 *)src;
                    u64 w1 = *(u64 *)(src + 8);
                    u64 w2 = *(u64 *)(src + 16);
                    u64 w3 = *(u64 *)(src + 24);
                    *(u64 *)dst = w0;
                    *(u64 *)(dst + 8) = w1;
                    *(u64 *)(dst + 16) = w2;
                    *(u64 *)(dst + 24) = w3;
                    src += 0x20;
                    dst += 0x20;
                } while (src != (u8 *)0x201FB400);
            }

            *(u64 *)dst = *(u64 *)src;
            *(u64 *)(dst + 8) = *(u64 *)(src + 8);
            ret_val = D_001FA480[0];
        }

        SignalSema(D_001DBFF8);
        return ret_val;
    }

    D_001DC038 = 0;
    SignalSema(D_001DBFF8);
    return 0;
}
