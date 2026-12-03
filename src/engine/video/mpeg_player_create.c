/* @orig func_001B8530 0x001B8530 */
#include "ps2types.h"
#include "engine/video/fmv_dma.h"

extern s32 heap_alloc(s32 size, s32 type, s32 align);
extern void sceMpegCreate(void *mp, s32 work_buf, s32 work_size);
extern void sceMpegAddCallback(void *mp, s32 type, u32 cb, s32 cb_arg);
extern void fmv_dma_init(FmvDmaCtx *ctx);
extern void fmv_dma_alloc(FmvDmaCtx *ctx);
extern void mpeg_player_set_fps_div(s32 player, s32 divisor);

/* Allocates and initializes a 0x1DD8B0-byte MPEG decoder/player instance and its FMV DMA uploader. */
s32 mpeg_player_create(void) {
    s32 player;

    player = heap_alloc(0x001DD8B0, 2, 0x40);
    sceMpegCreate((void *)(player + 0x001DD810), player + 0x000E0000, 0x000FC800);
    sceMpegAddCallback((void *)(player + 0x001DD810), 1, 0x001B7D10, player);
    fmv_dma_init((FmvDmaCtx *)(player + 0x001DD85C));
    fmv_dma_alloc((FmvDmaCtx *)(player + 0x001DD85C));

    *(s32 *)(player + 0x001DD86C) = -1;
    *(s32 *)(player + 0x001DD874) = -1;
    *(s32 *)(player + 0x001DD878) = 0;
    *(u8 *)(player + 0x001DD870) = 0;
    *(u8 *)(player + 0x001DD8A8) = 0;

    mpeg_player_set_fps_div(player, 0x21);
    return player;
}
