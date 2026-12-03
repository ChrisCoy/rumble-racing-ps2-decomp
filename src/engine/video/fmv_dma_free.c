#include "ps2types.h"
#include "engine/video/fmv_dma.h"

extern void heap_free(void *ptr); /* func_00121230 */

/* Frees the DMA tag and GIF packet buffers of an FmvDmaCtx and nulls both pointers. */
void fmv_dma_free(FmvDmaCtx *ctx)
{
    heap_free(ctx->tag_buf);
    ctx->tag_buf = NULL;
    heap_free(ctx->pkt_buf);
    ctx->pkt_buf = NULL;
}
