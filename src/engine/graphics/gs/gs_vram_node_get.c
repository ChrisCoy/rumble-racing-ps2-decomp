/* @orig func_0012AC00 0x0012AC00 */
#include "ps2types.h"
#include "engine/graphics/gs_vram.h"

extern void gs_vram_list_unlink(GsVramNode *node); /* func_0012AD80 */

/**
 * gs_vram_node_get - take a node from the allocator's pool (circular list headed at alloc->node_pool).
 * Returns the node unlinked from the pool, or 0 when the pool holds only its head (nothing to give).
 * @orig func_0012AC00
 */
GsVramNode *gs_vram_node_get(GsVramAlloc *alloc) {
    GsVramNode *node = alloc->node_pool;
    GsVramNode *next = node->next;
    if (next == node) {
        return 0;
    }
    alloc->node_pool = next;
    gs_vram_list_unlink(node);
    return node;
}
