/* @orig func_0016FC70 0x0016FC70 */
#include "ps2types.h"
#include "engine/graphics/prim.h"

/* The original reaches its callee with a frameless tail jump (`j`); the build disables sibling calls
   globally, so enable them here: callees then run at the original stack depth. */
#pragma GCC optimize ("optimize-sibling-calls")

extern PrimContext *g_prim_ctx; /* D_001EB0B0 */
extern void heap_free(u32 ptr); /* func_00121230 */

/**
 * prim_free_dma_pool - free g_prim_ctx->dma_pool_u32 via heap_free.
 *
 * Caller: prim_shutdown.
 * @orig func_0016FC70
 */
void prim_free_dma_pool(void)
{
    heap_free(g_prim_ctx->dma_pool_u32);
}
