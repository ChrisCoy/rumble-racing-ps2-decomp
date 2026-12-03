/* @orig func_001BCF10 0x001BCF10 */
#include "ps2types.h"

extern void sceGsSetDefStoreImage(void *store_img, s16 vram_bp, s32 vram_bw, s32 psm, s32 x, s32 y, s32 w, s32 h);
extern void FlushCache(s32 mode);
extern void sceGsExecStoreImage(void *store_img, void *dest);
extern s32 sceGsSyncPath(s32 mode);

extern u8 *D_001ED120; /* -0x45d0($gp) */

/**
 * Reads back the 8x5 sun-occlusion Z-buffer patch for viewport `view_idx` from
 * GS VRAM (`vram_bp` at +0x1A20) into EE RAM (+0x1980) via sceGsExecStoreImage.
 *
 * @orig func_001BCF10
 */
void fx_sun_readback_zbuf_patch(s32 view_idx)
{
    u8 store_img[112] __attribute__((aligned(16)));
    u8 *base = D_001ED120 + (view_idx << 8);
    s16 vram_bp = *(s16 *)(base + 0x1a20);
    void *dest = (void *)(base + 0x1980);

    sceGsSetDefStoreImage(store_img, vram_bp, 1, 0x30, 0x20, 0x10, 8, 5);
    FlushCache(0);
    sceGsExecStoreImage(store_img, dest);
    sceGsSyncPath(0);
}
