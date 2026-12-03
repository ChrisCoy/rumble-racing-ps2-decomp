#include "ps2types.h"
#include "engine/video/fmv_dma.h"

extern void *heap_alloc(u32 size, u32 mode, u32 align); /* func_00120E60 */

/* Allocates the DMA tag buffer (0xA820) and GIF packet buffer (0x1C000) for FMV uploads. */
void fmv_dma_alloc(FmvDmaCtx *ctx)
{
    ctx->tag_buf = heap_alloc(FMV_DMA_TAG_BUF_SIZE, 1, 0x10);
    ctx->pkt_buf = (FmvDmaQword *)heap_alloc(FMV_DMA_PKT_BUF_SIZE, 1, 0x10);
}
