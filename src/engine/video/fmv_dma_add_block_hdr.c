#include "ps2types.h"
#include "engine/video/fmv_dma.h"

extern void fmv_dma_add_ref(FmvDmaCtx *ctx, FmvDmaQword *pkt, s32 qwc); /* func_001A7C10 */

/*
 * Appends a 6-qword GS texture-upload header for one 16x16 RGBA32 MPEG macroblock:
 * BITBLTBUF (dbp, dbw), TRXPOS (dsax, dsay), TRXREG (16x16), TRXDIR (host->local),
 * followed by an IMAGE-mode GIF tag for 0x40 qwords (1024 bytes).
 */
void fmv_dma_add_block_hdr(FmvDmaCtx *ctx, s32 dbp, s32 width_px, s32 dst_x, s32 dst_y)
{
    s32 base_count = ctx->pkt_count;
    FmvDmaQword *buf = ctx->pkt_buf;
    s32 dbw;

    buf[base_count].lo = 0x1000000000008004ULL; /* NLOOP=4, EOP=1, A+D */
    buf[base_count].hi = FMV_GS_REG_AD;

    dbw = (width_px + 63) / 64;
    buf[base_count + 1].lo = ((u64)(u32)dbp << 32) | ((u64)dbw << 48);
    buf[base_count + 1].hi = FMV_GS_REG_BITBLTBUF;

    buf[base_count + 2].lo = ((u64)(u32)dst_x << 32) | ((u64)(u32)dst_y << 48);
    buf[base_count + 2].hi = FMV_GS_REG_TRXPOS;

    buf[base_count + 3].lo = 0x1000000010ULL; /* 16 x 16 pixels */
    buf[base_count + 3].hi = FMV_GS_REG_TRXREG;

    buf[base_count + 4].lo = 0; /* host -> local */
    buf[base_count + 4].hi = FMV_GS_REG_TRXDIR;

    buf[base_count + 5].lo = 0x800000000008040ULL; /* IMAGE mode, EOP=1, NLOOP=0x40 */
    buf[base_count + 5].hi = 0;

    fmv_dma_add_ref(ctx, &ctx->pkt_buf[ctx->pkt_count], (base_count + 6) - ctx->pkt_count);
    ctx->pkt_count = base_count + 6;
}
