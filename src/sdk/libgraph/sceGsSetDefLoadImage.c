/* @orig func_00100DC8 0x00100DC8 */
#include "ps2types.h"

/*
 * func_00100DC8 - sceGsSetDefLoadImage
 * Configures GIF/GS DMA image transfer buffer packet / load image environment.
 */

extern void printf(u32);

s32 sceGsSetDefLoadImage(u64 *packet, s32 dbp_in, s32 dbw_in, s32 psm_in, s32 x_in, s32 y_in, s32 w_in, s32 h_in) {
    s16 dbp = (s16)dbp_in;
    s16 dbw = (s16)dbw_in;
    s16 psm = (s16)psm_in;
    s16 x = (s16)x_in;
    s16 y = (s16)y_in;
    s16 w = (s16)w_in;
    s16 h = (s16)h_in;
    s32 size;
    s32 wh = (s32)w * (s32)h;

    switch (psm) {
        case 0:
        case 0x30:
            size = wh >> 2;
            break;
        case 1:
        case 0x31:
            size = (wh * 3) >> 4;
            break;
        case 2:
        case 10:
        case 0x32:
        case 0x3a:
            size = wh >> 3;
            break;
        case 0x13:
        case 0x1b:
            size = wh >> 4;
            break;
        case 0x14:
        case 0x24:
        case 0x2c:
            size = wh >> 5;
            break;
        default:
            size = 0;
            break;
    }

    if (size > 0x7fff) {
        printf(0x001E5B80);
        return 0;
    }

    /* Zero both GIFtags (matching sq $zero, 0($a0) and sq $zero, 0x50($a0)) */
    packet[0] = 0x1000000000000004ULL; /* NREG=1, FLG=0 (PACKED), EOP=0, NLOOP=4 */
    packet[1] = 0x000000000000000EULL; /* REGS0 = A+D */

    /* BITBLTBUF (0x50): DBP (bits 32..45), DBW (bits 48..53), DPSM (bits 56..61) */
    packet[2] = (((u64)(s64)dbp) << 32) | (((u64)(u16)dbw) << 48) | (((u64)(u8)psm) << 56);
    packet[3] = 0x50;

    /* TRXPOS (0x51): DSAX (bits 32..42), DSAY (bits 48..58) */
    packet[4] = (((u64)(s64)x) << 32) | (((u64)(u16)y) << 48);
    packet[5] = 0x51;

    /* TRXREG (0x52): RRW (bits 0..11), RRH (bits 32..43) */
    packet[6] = ((u64)(s64)w) | (((u64)(s64)h) << 32);
    packet[7] = 0x52;

    /* TRXDIR (0x53): Host to Local */
    packet[8] = 0;
    packet[9] = 0x53;

    /* IMAGE GIFtag: FLG=2 (bit 59), EOP=1 (bit 15), NLOOP=size */
    packet[10] = 0x0800000000008000ULL | (u64)(size & 0x7fff);
    packet[11] = 0;

    __asm__ volatile("sync" : : : "memory");

    return 6;
}
