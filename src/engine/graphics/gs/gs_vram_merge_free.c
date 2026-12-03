/* @orig func_0012AC50 0x0012AC50 */
#include "ps2types.h"
#include "engine/graphics/gs_vram.h"

extern GsVramNode *gs_vram_list_remove(GsVramNode *head, GsVramNode *node); /* func_0012ADB0 */
extern void gs_vram_node_put(GsVramAlloc *alloc, GsVramNode *node); /* func_0012ABF0 */

/**
 * gs_vram_merge_free - coalesce a freshly freed block with its neighbours in the offset-sorted free list.
 * Pass 1 looks at (freed->prev, its successor): when the first ends exactly where the next begins, their sizes are
 * added, the second node leaves the list and goes back to the node pool. Pass 2 repeats from the merged block, so
 * both the lower and the upper neighbour get absorbed. Returns the (possibly updated) list head. The loop stops early
 * when the list has a single block.
 * @orig func_0012AC50
 */
GsVramNode *gs_vram_merge_free(GsVramAlloc *alloc, GsVramNode *free_head, GsVramNode *freed) {
    GsVramNode *curr;
    s32 i;
    curr = freed->prev;
    for (i = 0; i < 2; i++) {
        GsVramNode *next;
        if (free_head->next == free_head) {
            break;
        }
        next = curr->next;
        if (next->offset == curr->offset + curr->size) {
            curr->size += next->size;
            free_head = gs_vram_list_remove(free_head, next);
            gs_vram_node_put(alloc, next);
            next = curr;
        }
        curr = next;
    }
    return free_head;
}
