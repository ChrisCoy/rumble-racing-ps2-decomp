/* @orig func_00111B28 0x00111B28 */
#include "ps2types.h"

/*
 * Callee declarations
 * 0x00111160: likely sceCdWait / buffer alloc / sema wait check
 * 0x0010C5C0: sceSifSendCmd / sceSifCallRpc
 * 0x001093C0: SignalSema
 */
extern s32 sceCd_scmd_lock_and_bind(s32 cmd);
extern s32 sceSifCallRpc(u32 cmd, u32 cid, u32 p1, u32 p2, u32 p3, void *buf, u32 size, u32 p4, s32);
extern s32 SignalSema(s32 sema);

/* Global semaphore and buffers */
extern s32 D_001DBFFC;
extern u8 D_001FB440[];
extern u8 D_001FB860[];

/* Structure returned via uncached pointer (0x20000000 | D_001FB440) */
struct CdRMResult {
    s32 status;
    s32 code;
    u8 data[16];
};

/*
 * func_00111B28 (_sceCdRM)
 * Sends CD/DVD RM command via SIF RPC and copies resulting data back to caller.
 */
s32 _sceCdRM(void *dst_data, s32 *dst_code) {
    struct CdRMResult *res;
    s32 status;

    if (sceCd_scmd_lock_and_bind(5) == 0) {
        return 0;
    }

    if (sceSifCallRpc((u32)D_001FB860, 0x1a, 0, 0, 0, D_001FB440, 0x18, 0, 0) < 0) {
        SignalSema(D_001DBFFC);
        return 0;
    }

    /* Convert buffer address to uncached segment (0x20000000) */
    res = (struct CdRMResult *)((u32)D_001FB440 | 0x20000000);

    /* Copy 16 bytes of data (using unaligned/64-bit loads and stores) */
    *(u64 *)((u8 *)dst_data + 0) = *(u64 *)((u8 *)res->data + 0);
    *(u64 *)((u8 *)dst_data + 8) = *(u64 *)((u8 *)res->data + 8);

    *dst_code = res->code;
    status = res->status;

    SignalSema(D_001DBFFC);

    return status;
}
