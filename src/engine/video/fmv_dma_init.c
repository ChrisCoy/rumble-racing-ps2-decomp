#include "ps2types.h"
#include "engine/video/fmv_dma.h"

/* Clears the DMA tag and GIF packet buffer pointers on an FmvDmaCtx. */
void fmv_dma_init(FmvDmaCtx *ctx)
{
    ctx->tag_buf = NULL;
    ctx->pkt_buf = NULL;
}
