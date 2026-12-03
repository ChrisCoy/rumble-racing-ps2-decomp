/* @orig func_00100FB0 0x00100FB0 */
#include "ps2types.h"

// Original name: sceGsSetDefStoreImage
// Sets up a GS packet / structure to store an image (download from GS / VRAM to main memory).
s32 sceGsSetDefStoreImage(u32 *packet, s32 dbp_in, s32 dbw, s32 dpsm_in, s32 x_in, s32 y, s32 w_in, s32 h_in) {
    s16 dbp = (s16)dbp_in;
    s16 dpsm = (s16)dpsm_in;
    s16 x = (s16)x_in;
    s16 w = (s16)w_in;
    s16 h = (s16)h_in;
    u64 *p64 = (u64 *)packet;

    // Direct GIFtag / register setup for image store operation
    packet[1] = 0x06008000;
    p64[13] = 0x53; // GS_REG_FINISH or similar tag
    packet[2] = 0x13000000;
    packet[3] = 0x50000006;

    p64[2] = 0x1000000000008005ULL;
    p64[3] = 0x0EULL;

    // BITBLTBUF register: SBP, SBW, SPSM
    p64[4] = (u64)(s64)dbp | (u64)(s64)(s32)((u32)dbw << 16) | (u64)((s64)dpsm << 24);
    p64[5] = 0x50; // GS_REG_BITBLTBUF

    // TRXPOS register: SSAX, SSAY
    p64[6] = (u64)(s64)x | (u64)(s64)(s32)((u32)y << 16);
    p64[7] = 0x51; // GS_REG_TRXPOS

    // TRXREG register: RRW, RRH
    p64[8] = (u64)(s64)w | (u64)((s64)h << 32);
    p64[9] = 0x52; // GS_REG_TRXREG

    p64[11] = 0x61; // GS_REG_TRXDIR
    p64[12] = 1;    // TRXDIR: Local -> Host (Store)

    packet[0] = 0;
    p64[10] = 0;

    asm volatile("sync" : : : "memory");

    return 7;
}
