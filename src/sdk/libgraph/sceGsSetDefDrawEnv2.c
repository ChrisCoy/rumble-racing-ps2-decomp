/* @orig func_00101988 0x00101988 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern s32 sceGszbufaddr(s32 psm, s32 w, s32 h);

/*
 * sceGsSetDefDrawEnv2 (0x00101988)
 *
 * Initializes a GS DRAWENV2 packet buffer with standard GS register tags and settings:
 * - FRAME_2 (0x4d)
 * - ZBUF_2 (0x4f)
 * - XYOFFSET_2 (0x19)
 * - SCISSOR_2 (0x41)
 * - PRMODECONT (0x1a)
 * - COLCLAMP (0x46)
 * - DTHE (0x45)
 * - TEST_2 (0x48)
 *
 * Returns 8 (number of register pairs set).
 */
s32 sceGsSetDefDrawEnv2(u64 *drawenv, s32 psm_in, s32 w_in, s32 h_in, s32 ztest_in, s32 zpsm_in) {
    s16 psm = (s16)psm_in;
    s16 w = (s16)w_in;
    s16 h = (s16)h_in;
    s16 ztest = (s16)ztest_in;
    s16 zpsm = (s16)zpsm_in;
    u64 val;
    s64 off_x;
    s64 off_y;
    s16 fbp;

    /* FRAME_2: fbw = (w >> 6) & 0x3f, psm = psm & 0xf */
    drawenv[1] = 0x4d;
    drawenv[0] = ((u64)((w >> 6) & 0x3f) << 16) | ((u64)(psm & 0xf) << 24);

    /* ZBUF_2: address calculated by func_00100578, zpsm & 0xf, zmask based on ztest */
    drawenv[3] = 0x4f;
    fbp = (s16)sceGszbufaddr(psm, w, h);
    val = (u64)(s64)fbp | ((u64)(zpsm & 0xf) << 24);
    if (ztest == 0) {
        val |= ((u64)0x8000 << 17); /* 0x100000000ULL: zmask = 1 */
    }
    drawenv[2] = val;

    /* XYOFFSET_2: Center offset (0x800 - w/2) << 4, (0x800 - h/2) << 4 */
    off_x = (s64)(s32)(0x800 - (w >> 1));
    off_y = (s64)(s32)(0x800 - (h >> 1));
    drawenv[5] = 0x19;
    drawenv[4] = (off_x << 4) | (off_y << 36);

    /* SCISSOR_2: (w - 1) << 16 | (h - 1) << 48 */
    drawenv[7] = 0x41;
    drawenv[6] = ((u64)(s64)(w - 1) << 16) | ((u64)(s64)(h - 1) << 48);

    /* PRMODECONT: enable primitive mode control */
    drawenv[9] = 0x1a;
    drawenv[8] |= 1;

    /* COLCLAMP: clamp color */
    drawenv[11] = 0x46;
    drawenv[10] |= 1;

    /* DTHE: dither enable if psm & 2 */
    drawenv[13] = 0x45;
    if (psm & 2) {
        drawenv[12] |= 1;
    } else {
        drawenv[12] &= ~1ULL;
    }

    /* TEST_2: test settings depending on ztest */
    drawenv[15] = 0x48;
    if (ztest != 0) {
        drawenv[14] = ((u64)(ztest & 3) << 17) | 0x10000;
    } else {
        drawenv[14] = 0x30000;
    }

    __asm__ volatile("sync" ::: "memory");

    return 8;
}
