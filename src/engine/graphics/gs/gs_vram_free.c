/* @orig func_0012AAF0 0x0012AAF0 */
#include "ps2types.h"
#include "engine/graphics/gs_vram.h"

extern GsVramNode *gs_vram_list_remove(GsVramNode *head, GsVramNode *node); /* func_0012ADB0 */
extern GsVramNode *gs_vram_list_insert_sorted(GsVramNode *head, GsVramNode *node); /* func_0012AE00 */
extern GsVramNode *gs_vram_merge_free(GsVramAlloc *alloc, GsVramNode *free_head, GsVramNode *freed); /* func_0012AC50 */

/**
 * gs_vram_free - give back the block that gs_vram_alloc returned as `handle`.
 * Finds the live block with offset == handle - base_offset, moves it from the used list to the offset-sorted free
 * list (total_free grows) and merges it with its free neighbours. A handle that is not found is ignored (the used list must not be empty: the walk starts at its head).
 * 8 callers, among them text_font_destroy and text_palettes_free.
 * @orig func_0012AAF0
 */
void gs_vram_free(GsVramAlloc *alloc, s32 handle)
{
    GsVramNode *head = alloc->used_list;
    GsVramNode *curr = head;
    s32 offset = handle - alloc->base_offset;

    do {
        if (curr->offset == offset) {
            alloc->total_free += curr->size;
            alloc->used_list = gs_vram_list_remove(alloc->used_list, curr);
            alloc->free_list = gs_vram_list_insert_sorted(alloc->free_list, curr);
            alloc->free_list = gs_vram_merge_free(alloc, alloc->free_list, curr);
            return;
        }
        curr = curr->next;
    } while (curr != head);
}
