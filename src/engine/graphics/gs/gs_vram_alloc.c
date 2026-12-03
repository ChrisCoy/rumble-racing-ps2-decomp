/* @orig func_0012A9F0 0x0012A9F0 */
#include "ps2types.h"
#include "engine/graphics/gs_vram.h"

extern GsVramNode *gs_vram_node_get(GsVramAlloc *alloc); /* func_0012AC00 */
extern GsVramNode *gs_vram_list_remove(GsVramNode *head, GsVramNode *node); /* func_0012ADB0 */
extern GsVramNode *gs_vram_list_insert_sorted(GsVramNode *head, GsVramNode *node); /* func_0012AE00 */

/**
 * gs_vram_alloc - take `size` units from the allocator and return their address (offset + base_offset).
 * An exact-size free block is used whole; otherwise the LARGEST free block is split and the front `size` units
 * go to a fresh node (taken from the node pool). The block is entered in the used list and total_free drops.
 * The result is a GS block address (the destination of sceGsSetDefLoadImage). 8 callers.
 * No out-of-space handling: with no free block the list is empty and the walk below is not valid.
 * @orig func_0012A9F0
 */
s32 gs_vram_alloc(GsVramAlloc *alloc, s32 size) {
    GsVramNode *head = alloc->free_list;
    GsVramNode *curr = head;
    GsVramNode *best = head;
    GsVramNode *chosen;

    do {
        chosen = curr;
        if (curr->size == size) {
            break;
        }
        if (best->size < curr->size) {
            best = curr;
        }
        curr = curr->next;
        chosen = best;
    } while (curr != head);

    if (chosen->size == size) {
        alloc->free_list = gs_vram_list_remove(head, chosen);
    } else {
        GsVramNode *new_blk = gs_vram_node_get(alloc);
        new_blk->size = size;
        new_blk->offset = chosen->offset;
        chosen->size -= size;
        chosen->offset += size;
        chosen = new_blk;
    }

    alloc->used_list = gs_vram_list_insert_sorted(alloc->used_list, chosen);
    alloc->total_free -= size;

    return chosen->offset + alloc->base_offset;
}
