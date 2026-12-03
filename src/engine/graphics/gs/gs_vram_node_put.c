/* @orig func_0012ABF0 0x0012ABF0 */
#include "ps2types.h"
#include "engine/graphics/gs_vram.h"

/* The original reaches its callee with a frameless tail jump (`j`); the build disables sibling calls
   globally, so enable them here: callees then run at the original stack depth. */
#pragma GCC optimize ("optimize-sibling-calls")
extern void gs_vram_list_insert_after(GsVramNode *node, GsVramNode *new_node); /* func_0012AD20 */

/**
 * gs_vram_node_put - return an unused node to the allocator's pool (inserted after the pool head).
 * @orig func_0012ABF0
 */
void gs_vram_node_put(GsVramAlloc *alloc, GsVramNode *node)
{
    gs_vram_list_insert_after(alloc->node_pool, node);
}
