#include "ps2types.h"
#include "engine/video/fmv_dma.h"

/* Appends a 16-byte DMA REF tag (ID=3, qwc=`qwc`, addr=`data_addr`) to ctx->tag_buf. */
void fmv_dma_add_ref(FmvDmaCtx *ctx, u32 data_addr, s32 qwc)
{
    u32 idx = (u32)ctx->tag_count;
    u8 *buf = (u8 *)ctx->tag_buf;
    u64 tag = ((u64)data_addr << 32) | (u64)(u32)(qwc | 0x30000000);
    u32 *slot = (u32 *)(buf + (idx << 4));
    slot[0] = 0; slot[1] = 0; slot[2] = 0; slot[3] = 0;
    idx = (u32)ctx->tag_count;
    buf = (u8 *)ctx->tag_buf;
    *(u64 *)(buf + (idx << 4)) = tag;
    ctx->tag_count = (s32)((u32)ctx->tag_count + 1u);
}
