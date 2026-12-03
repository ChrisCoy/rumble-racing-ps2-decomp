/* @orig func_00121720 0x00121720 */
#include "ps2types.h"

/* The original reaches its callee with a frameless tail jump (`j`); the build disables sibling calls
   globally, so enable them here: callees then run at the original stack depth. */
#pragma GCC optimize ("optimize-sibling-calls")

extern void heap_free(u32 ptr);

/**
 * Destroys a freelist pool by tail-calling heap_free.
 *
 * @orig func_00121720
 */
void freelist_pool_destroy(u32 pool)
{
    heap_free(pool);
}
