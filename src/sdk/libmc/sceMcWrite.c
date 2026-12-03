/* @orig func_00112C70 0x00112C70 */
#include "ps2types.h"

/* Addresses referenced in code:
 * 0x001dc058: D_001DC058 (state / busy flag, checked at start, set to 6 on success)
 * 0x001fbaa4: 0x001fba80 + 0x24 -> D_001FBA80 struct / array member
 * 0x001fbb00: struct at D_001FBB00:
 *   +0x00: param_1 (fd / handle)
 *   +0x0c: remaining length / offset
 *   +0x14: chunk / unaligned length
 *   +0x18: next buffer pointer
 *   +0x20: byte buffer for unaligned copy
 * 0x001fd040: D_001FD040
 *
 * Callee 0x00109620: FlushCache(0)
 * Callee 0x0010C5C0: sceSifSendCmd / internal RPC call
 */

extern s32 D_001DC058;
extern s32 D_001FBA80[];
extern u8 D_001FBB00[];
extern u8 D_001FD040[];

extern void FlushCache(s32);
extern s32 sceSifCallRpc(void *, s32, s32, void *, s32, void *, s32, s32, s32);

/*
 * sceMcWrite:
 * Initiates an asynchronous write to a memory card file.
 * Handles unaligned initial slice buffering before issuing the command.
 */
s32 sceMcWrite(s32 fd, const u8 *buf, s32 size) {
    s32 ret;
    u32 slice;
    u32 i;

    ret = D_001DC058;
    if (ret != 0) {
        return ret;
    }

    if (*(s32 *)((u8 *)D_001FBA80 + 0x24) == 0) {
        return -100;
    }

    if (size < 0x11) {
        *(s32 *)(D_001FBB00 + 0x00) = fd;
        *(s32 *)(D_001FBB00 + 0x14) = size;
        *(s32 *)(D_001FBB00 + 0x18) = 0;
        *(s32 *)(D_001FBB00 + 0x0c) = 0;
    } else {
        slice = (((uintptr_t)buf - 1) & ~0xf) - ((uintptr_t)buf - 0x10);
        *(s32 *)(D_001FBB00 + 0x00) = fd;
        *(s32 *)(D_001FBB00 + 0x18) = (s32)(uintptr_t)(buf + slice);
        *(s32 *)(D_001FBB00 + 0x0c) = size - slice;
        *(s32 *)(D_001FBB00 + 0x14) = slice;
    }

    slice = *(u32 *)(D_001FBB00 + 0x14);
    for (i = 0; i < slice; i++) {
        D_001FBB00[0x20 + i] = buf[i];
    }

    FlushCache(0);

    ret = sceSifCallRpc(D_001FBA80, 6, 1, D_001FBB00, 0x30, D_001FD040, 4, 0, 0);
    if (ret == 0) {
        D_001DC058 = 6;
    }

    return ret;
}
