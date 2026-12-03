/* @orig func_0016FD40 0x0016FD40 */
#include "ps2types.h"
#include "engine/graphics/prim.h"

extern PrimContext *g_prim_ctx_gp; /* D_FFFF99C0 (-0x6640($gp)) */

/**
 * prim_reset_buffer - reset dma_cursor to dma_pool + frame_idx * 0x19640 and clear qwc_count.
 *
 * 6 callers (prim_select_frame, func_00165B50, func_00183440, func_001B7FE0, func_001B9090, func_001CC950).
 * @orig func_0016FD40
 */
void prim_reset_buffer(void) {
    PrimContext *ctx = g_prim_ctx_gp;
    s32 frame = ctx->frame_idx;
    /* frame * 0x19640 (104000) via shift-add sequence matching original codegen */
    s32 offset = (frame << 6) + frame;
    offset = offset + (offset << 2);
    offset = offset + (offset << 2);
    offset = offset << 6;
    ctx->dma_cursor_addr = ctx->dma_pool_addr + offset;
    ctx->qwc_count = 0;
}
