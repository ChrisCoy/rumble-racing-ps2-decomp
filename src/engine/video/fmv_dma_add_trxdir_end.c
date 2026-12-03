#include "ps2types.h"
#include "engine/video/fmv_dma.h"

extern void fmv_dma_add_ref(FmvDmaCtx *ctx, FmvDmaQword *pkt, s32 qwc); /* func_001A7C10 */

/* Appends a 2-qword GS TRXDIR=3 (transfer deactivate) packet to the FMV DMA chain. */
void fmv_dma_add_trxdir_end(FmvDmaCtx *ctx)
{
    s32 count = ctx->pkt_count;
    FmvDmaQword *entries = ctx->pkt_buf;

    entries[count].lo = 0x1000000000008001ULL;
    entries[count].hi = FMV_GS_REG_AD;

    entries[count + 1].lo = 3; /* deactivate transmission */
    entries[count + 1].hi = FMV_GS_REG_TRXDIR;

    fmv_dma_add_ref(ctx, &ctx->pkt_buf[ctx->pkt_count], (count + 2) - ctx->pkt_count);
    ctx->pkt_count = count + 2;
}
