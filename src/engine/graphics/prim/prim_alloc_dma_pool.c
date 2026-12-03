/* @orig func_0016FC40 0x0016FC40 */
#include "ps2types.h"
#include "engine/graphics/prim.h"

extern PrimContext *g_prim_ctx_gp; /* D_FFFF99C0 (-0x6640($gp)) */
extern void *heap_alloc(u32 size, s32 mode, s32 align); /* func_00120E60 */

/**
 * prim_alloc_dma_pool - allocate the 0x32C80-byte double-buffered GIF packet pool for prim_draw.
 *
 * Caller: prim_init.
 * @orig func_0016FC40
 */
void prim_alloc_dma_pool(void)
{
    void *pool = heap_alloc(PRIM_DMA_POOL_SIZE, 2, 0x10);
    g_prim_ctx_gp->dma_pool_ptr = pool;
}
