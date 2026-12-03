/* @orig func_00101BF0 0x00101BF0 */
#include "ps2types.h"

/*
 * sceGsSetDefDBuffDc (0x00101BF0)
 * Sets up double buffering draw context structures.
 */

extern u64 *gs_get_graph_state(void);
extern void sceGsSetDefDispEnv(void *dbuff, s32 psm, s32 w, s32 h, s32 ztest, s32 zpsm);
extern void sceGsSetDefDrawEnv(void *ctx, s32 psm, s32 w, s32 h, s32 fbp, s32 zbp);
extern void sceGsSetDefDrawEnv2(void *ctx, s32 psm, s32 w, s32 h, s32 fbp, s32 zbp);
extern void sceGsSetDefClear(void *clear, s16 ztest, s16 x, s16 y, s16 w, s16 h, u8 r, u8 g, u8 b, u8 a, u32 z);
extern s32 sceGszbufaddr(s32 psm, s32 w, s32 h);

void sceGsSetDefDBuffDc(u8 *db, s32 psm_in, s32 w_in, s32 h_in, s32 ztest_in, s32 zbp_in, s32 psm_flag_in)
{
    s16 psm = (s16)psm_in;
    s16 w = (s16)w_in;
    s16 h = (s16)h_in;
    s16 ztest = (s16)ztest_in;
    s16 zbp = (s16)zbp_in;
    s16 psm_flag = (s16)psm_flag_in;
    u64 *pVer;
    s32 fbp_val;
    u64 v_or;
    u64 reg_val;

    pVer = gs_get_graph_state();

    sceGsSetDefDispEnv(db, psm, w, h, 0, 0);
    sceGsSetDefDispEnv(db + 0x28, psm, w, h, 0, 0);
    sceGsSetDefDrawEnv(db + 0x60, psm, w, h, ztest, zbp);
    sceGsSetDefDrawEnv2(db + 0xe0, psm, w, h, ztest, zbp);
    sceGsSetDefDrawEnv(db + 0x1d0, psm, w, h, ztest, zbp);
    sceGsSetDefDrawEnv2(db + 0x250, psm, w, h, ztest, zbp);

    if (psm_flag != 0) {
        s16 half_w = (s16)(0x800 - (w >> 1));
        s16 half_h = (s16)(0x800 - (h >> 1));
        sceGsSetDefClear(db + 0x160, ztest, half_w, half_h, w, h, 0, 0, 0, 0, 0);
        sceGsSetDefClear(db + 0x2d0, ztest, half_w, half_h, w, h, 0, 0, 0, 0, 0);
    }

    v_or = (psm_flag != 0) ? 0x16 : 0x10;

    *(u64 *)(db + 0x50) = 0x1000000000008000ULL | v_or;
    *(u64 *)(db + 0x58) = 0x0eULL;

    *(u64 *)(db + 0x1c0) = 0x1000000000008000ULL | v_or;
    *(u64 *)(db + 0x1c8) = 0x0eULL;

    fbp_val = sceGszbufaddr(psm, w, h);

    if (((*pVer & 0x0000FFFF0000FFFFULL) == 0x0000000100000001ULL) || (*(s16 *)pVer == 0)) {
        s32 fbp_shift = fbp_val >> 1;
        s16 fbp_half = (s16)fbp_shift;
        u64 fbp_mask1 = (u64)(fbp_shift & 0x1ff);
        u64 fbp_mask2 = (u64)(fbp_half & 0x1ff);

        *(u64 *)(db + 0xe0) = (*(u64 *)(db + 0xe0) & ~0x1ffULL) | fbp_mask1;
        *(u64 *)(db + 0x38) = (*(u64 *)(db + 0x38) & ~0x1ffULL) | fbp_mask2;
        *(u64 *)(db + 0x60) = (*(u64 *)(db + 0x60) & ~0x1ffULL) | fbp_mask1;
    }
}
