#include "ps2types.h"

/* Render state pointer (-0x7b50($gp), D_001E9BA0). */
#define RENDER_STATE_PTR ((u8 *)GP32(-0x7B50))

/*
 * render_set_gs_bitblt (@orig func_0012E800)
 *
 * Packs GS BITBLTBUF (+0x5C0), TRXDIR (+0x5D0 = 2, local->local), TRXPOS
 * (+0x5E0), and TRXREG (+0x5F0) shadow fields in g_render_state, and marks
 * dirty bit 0x10000000 in +0x600.
 */
void render_set_gs_bitblt(u16 sbp, u16 dbp, u8 psm, u16 rrw, u16 rrh, s32 sbw_px,
                          u16 ssax, u16 ssay, s32 dbw_px, u16 dsax, u16 dsay)
{
    u8 *rs = RENDER_STATE_PTR;

    *(u16 *)(rs + 0x5c0) = (*(u16 *)(rs + 0x5c0) & (u16)~0x3fff) | (sbp & 0x3fff);
    *(u16 *)(rs + 0x5c4) = (*(u16 *)(rs + 0x5c4) & (u16)~0x3fff) | (dbp & 0x3fff);
    *(u8 *)(rs + 0x5c7) = (*(u8 *)(rs + 0x5c7) & (u8)~0x3f) | (psm & 0x3f);
    *(u8 *)(rs + 0x5c3) = (*(u8 *)(rs + 0x5c3) & (u8)~0x3f) | (psm & 0x3f);

    s32 dbw = (dbw_px + 0x3f) / 64;
    *(u8 *)(rs + 0x5c6) = (*(u8 *)(rs + 0x5c6) & (u8)~0x3f) | ((u8)dbw & 0x3f);

    s32 sbw = (sbw_px + 0x3f) / 64;
    *(u8 *)(rs + 0x5c2) = (*(u8 *)(rs + 0x5c2) & (u8)~0x3f) | ((u8)sbw & 0x3f);

    *(u16 *)(rs + 0x5f0) = (*(u16 *)(rs + 0x5f0) & (u16)~0x0fff) | (rrw & 0x0fff);
    *(u16 *)(rs + 0x5f4) = (*(u16 *)(rs + 0x5f4) & (u16)~0x0fff) | (rrh & 0x0fff);

    *(u16 *)(rs + 0x5e0) = (*(u16 *)(rs + 0x5e0) & (u16)~0x07ff) | (ssax & 0x07ff);
    *(u16 *)(rs + 0x5e2) = (*(u16 *)(rs + 0x5e2) & (u16)~0x07ff) | (ssay & 0x07ff);
    *(u16 *)(rs + 0x5e4) = (*(u16 *)(rs + 0x5e4) & (u16)~0x07ff) | (dsax & 0x07ff);
    *(u16 *)(rs + 0x5e6) = (*(u16 *)(rs + 0x5e6) & (u16)~0x07ff) | (dsay & 0x07ff);
    *(u8 *)(rs + 0x5e7) = *(u8 *)(rs + 0x5e7) & (u8)~0x18;

    *(u8 *)(rs + 0x5d0) = (*(u8 *)(rs + 0x5d0) & (u8)~0x03) | 2;
    *(u64 *)(rs + 0x600) = *(u64 *)(rs + 0x600) | 0x10000000ULL;
}
