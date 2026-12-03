#include "ps2types.h"
#include "engine/video/fmv_dma.h"

extern void FlushCache(s32 mode);

/*
 * Terminates the final DMA tag in `ctx->tag_buf` (clearing ID bits to END),
 * waits for GIF DMA idle, flushes DCache, and kicks DMAC channel 2 in chain mode.
 */
void fmv_dma_kick(FmvDmaCtx *ctx)
{
    u64 *last_qw_ptr;
    u32 tadr;

    tadr = (u32)ctx->tag_buf;
    last_qw_ptr = (u64 *)(((u32)ctx->tag_count << 4) + tadr - 0x10);
    *last_qw_ptr &= 0xFFFFFFFF8FFFFFFFULL;

    while ((FMV_REG_D_STAT & FMV_D_STAT_GIF_BIT) == 0) {
    }

    FlushCache(0);

    FMV_REG_D2_QWC = 0;
    FMV_REG_D2_TADR = tadr;
    FMV_REG_D_STAT = FMV_D_STAT_GIF_BIT;
    FMV_REG_D2_CHCR = FMV_D2_CHCR_CHAIN_GO;
}
