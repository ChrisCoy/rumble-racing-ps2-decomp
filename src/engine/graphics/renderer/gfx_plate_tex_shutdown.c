#include "ps2types.h"

extern void gs_vram_free(u32 alloc_addr, u32 block); /* func_0012AAF0 */

/* License-plate texture slot table (-0x3C50($gp)): 2 entries of 0x30 bytes. */
extern u32 *D_001EDAA0;

#define GS_VRAM_TEX_ALLOC_BASE   0x001FD0B0
#define GS_VRAM_TEX_ALLOC_STRIDE 0x414
#define GS_VRAM_CLUT_ALLOC_ADDR  0x001F0260

/*
 * gfx_plate_tex_shutdown (@orig func_001CC020)
 *
 * Frees the 2 dynamic license-plate texture + CLUT VRAM allocations stored
 * in D_001EDAA0 and clears their handles.
 */
void gfx_plate_tex_shutdown(void)
{
    u32 *entry = D_001EDAA0;
    s32 i;

    for (i = 0; i < 2; i++) {
        u32 tex_handle = *entry;
        s32 bank_idx = ((s32)tex_handle >> 16) & 3;
        gs_vram_free(GS_VRAM_TEX_ALLOC_BASE + bank_idx * GS_VRAM_TEX_ALLOC_STRIDE, tex_handle & 0xFFFCFFFF);
        *entry = 0;

        gs_vram_free(GS_VRAM_CLUT_ALLOC_ADDR, entry[1]);
        entry[1] = 0;

        entry = (u32 *)((u8 *)entry + 0x30);
    }
}
