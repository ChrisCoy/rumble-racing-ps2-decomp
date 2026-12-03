/* @orig func_001B8650 0x001B8650 */
#include "ps2types.h"

extern s32 mpeg_is_ready_stub(void); /* sceMpegDelete (original passes &D_001DD810[player] in $a0) */
extern void mpeg_bind_slot(s32 slot, s32 player);
extern void gs_vram_free(void *alloc, s32 handle);
extern void fmv_dma_free(void *ctx);
extern void heap_free(s32 ptr);

extern u8 D_001DD810[];
extern u8 D_001DD85C[];
extern s32 D_001DD86C[];
extern s32 D_001DD874[];
extern u8 D_001F0260; /* small-block GS VRAM allocator */

/* Unbinds, frees VRAM/DMA resources, deletes the sceMpeg context, and frees an MPEG player instance. */
void mpeg_player_destroy(s32 player)
{
    s32 slot;
    s32 vram_handle;

    slot = *(s32 *)((u8 *)&D_001DD86C + player);
    if (slot != -1) {
        mpeg_bind_slot(slot, 0);
    }

    vram_handle = *(s32 *)((u8 *)&D_001DD874 + player);
    if (vram_handle != -1) {
        gs_vram_free(&D_001F0260, vram_handle);
    }

    fmv_dma_free((u8 *)&D_001DD85C + player);
    mpeg_is_ready_stub();
    heap_free(player);
}
