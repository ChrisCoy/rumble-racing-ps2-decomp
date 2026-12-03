#include "ps2types.h"
#include "engine/video/fmv_dma.h"

/* Resets the DMA tag and GIF packet cursors on an FmvDmaCtx to zero. */
void fmv_dma_reset(FmvDmaCtx *ctx)
{
    ctx->tag_count = 0;
    ctx->pkt_count = 0;
}
