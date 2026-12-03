#include "ps2types.h"

extern void sceGsSetHalfOffset(void *draw_env, s32 x, s32 y, s16 field); /* func_00101900 */
extern void sceGsSetHalfOffset2(void *draw_env, s32 x, s32 y, s16 field); /* func_00101B68 */
extern s32  sceGsSyncV(void);
extern void FlushCache(s32 mode);
extern void sceGsSwapDBuffDc(void *db, s32 frame);
extern s32  sceGsSyncPath(s32 mode);

extern s32 D_001EF384;   /* frame counter */
extern s16 D_001EF380;   /* interlace field parity */
extern u8  D_001EF0B0[]; /* DBuffDc draw0 env (buf 0) */
extern u8  D_001EF220[]; /* DBuffDc draw0 env (buf 1) */
extern u8  D_001EF130[]; /* DBuffDc draw1 env (buf 0) */
extern u8  D_001EF2A0[]; /* DBuffDc draw1 env (buf 1) */
extern u8  D_001EF050[]; /* sceGsDBuffDc */

/*
 * Presents the completed frame: sets interlaced half-pixel offsets, increments
 * the frame counter, waits for VSync, flushes cache, swaps DBuffDc, and syncs GS path.
 */
void gs_swap_buffers(void)
{
    sceGsSetHalfOffset((D_001EF384 & 1) ? D_001EF220 : D_001EF0B0, 0x800, 0x800, D_001EF380);
    sceGsSetHalfOffset2((D_001EF384 & 1) ? D_001EF2A0 : D_001EF130, 0x800, 0x800, D_001EF380);

    D_001EF384++;
    D_001EF380 = (sceGsSyncV() == 0);

    FlushCache(0);
    sceGsSwapDBuffDc(D_001EF050, D_001EF384);
    sceGsSyncPath(0);
}
