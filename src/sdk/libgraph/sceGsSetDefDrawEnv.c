/* @orig func_00100640 0x00100640 */
#include "ps2types.h"

/* Callee declaration */
extern s32 sceGszbufaddr(s32, s32, s32);

/*
 * func_00100640 (sceGsSetDefDrawEnv)
 * Sets up the default GS drawing environment registers/packet.
 * Returns 8 (number of QWORDs or register pairs).
 */
s32 sceGsSetDefDrawEnv(u64 *drawEnv, s32 psm_in, s32 width_in, s32 height_in, s32 ztest_in, s32 zpsm_in) {
    s16 psm = (s16)psm_in;
    s16 width = (s16)width_in;
    s16 height = (s16)height_in;
    s16 ztest = (s16)ztest_in;
    s16 zpsm = (s16)zpsm_in;
    u64 val;
    s16 fbp;

    /* FRAME_1: (width + 63) / 64 width in blocks, and PSM */
    drawEnv[1] = 0x4c;
    drawEnv[0] = ((u64)(((s32)width + 0x3f) >> 6) & 0x3f) << 16 | ((u64)(psm & 0xf) << 24);

    drawEnv[3] = 0x4e;

    fbp = (s16)sceGszbufaddr(psm, width, height);
    val = (u64)(s64)fbp | ((u64)(zpsm & 0xf) << 24);
    if (ztest == 0) {
        val |= (u64)0x8000 << 17; /* 0x100000000ULL: ZBUF bit */
    }
    drawEnv[2] = val;

    /* XYOFFSET_1: center at (2048 - width/2, 2048 - height/2) in 16.16 (scaled by 16) */
    drawEnv[5] = 0x18;
    drawEnv[4] = ((u64)(s64)(0x800 - (s16)(width >> 1)) << 4) |
                 ((u64)(s64)(0x800 - (s16)(height >> 1)) << 36);

    /* PRMODECONT, etc. */
    drawEnv[7] = 0x40;
    drawEnv[6] = ((u64)(s64)(width - 1) << 16) | ((u64)(s64)(height - 1) << 48);

    drawEnv[9] = 0x1a;
    drawEnv[8] |= 1;

    drawEnv[11] = 0x46;
    drawEnv[10] |= 1;

    drawEnv[13] = 0x45;
    if (psm & 2) {
        drawEnv[12] |= 1;
    } else {
        drawEnv[12] &= ~1ULL;
    }

    drawEnv[15] = 0x47;
    if (ztest == 0) {
        drawEnv[14] = 0x30000;
    } else {
        drawEnv[14] = ((u64)(ztest & 3) << 17) | 0x10000;
    }

    __asm__ volatile("sync");

    return 8;
}
