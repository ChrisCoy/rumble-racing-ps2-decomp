/* @orig func_0016FD20 0x0016FD20 */
#include "ps2types.h"

/* The original reaches its callee with a frameless tail jump (`j`); the build disables sibling calls
   globally, so enable them here: callees then run at the original stack depth. */
#pragma GCC optimize ("optimize-sibling-calls")

extern void prim_free_dma_pool(void); /* func_0016FC70 */

/**
 * prim_shutdown - release the primitive renderer's DMA packet pool.
 *
 * 2 callers (func_00165780, func_001CFF60).
 * @orig func_0016FD20
 */
void prim_shutdown(void)
{
    prim_free_dma_pool();
}
