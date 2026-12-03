#include "ps2types.h"
#include "engine/video/fmv_dma.h"

extern void fmv_dma_add_ref(FmvDmaCtx *ctx, FmvDmaQword *pkt, s32 qwc); /* func_001A7C10 */

/* Appends a 2-qword GS TEXFLUSH A+D packet and references it in the DMA tag chain. */
void fmv_dma_add_texflush(FmvDmaCtx *ctx)
{
    s32 old_count = ctx->pkt_count;
    FmvDmaQword *base = ctx->pkt_buf;
    FmvDmaQword *gif_tag = &base[old_count];
    FmvDmaQword *reg_write = &base[old_count + 1];

    gif_tag->lo = 0x1000000000008001ULL; /* NLOOP=1, EOP=1, FLG=PACKED, NREG=1 */
    gif_tag->hi = FMV_GS_REG_AD;

    reg_write->lo = 0ULL;
    reg_write->hi = FMV_GS_REG_TEXFLUSH;

    s32 cur_count = ctx->pkt_count;
    fmv_dma_add_ref(ctx, &ctx->pkt_buf[cur_count], (old_count + 2) - cur_count);
    ctx->pkt_count = old_count + 2;
}
