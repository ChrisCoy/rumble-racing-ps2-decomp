/* @orig func_001234B0 0x001234B0 */
#include "ps2types.h"

/* The original reaches its callee with a frameless tail jump (`j`); the build disables sibling calls
   globally, so enable them here: callees then run at the original stack depth. */
#pragma GCC optimize ("optimize-sibling-calls")

extern void heap_free(u32 ptr); /* func_00121230 */

/**
 * RR_HandleRLst - discard an 'RLst' resource node by tail-calling heap_free.
 *
 * Caller: res_dispatch_chunks.
 * @orig func_001234B0
 */
void RR_HandleRLst(u32 node)
{
    heap_free(node);
}
