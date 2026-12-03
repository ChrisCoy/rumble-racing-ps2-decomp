/* @orig func_0012A950 0x0012A950 */
#include "ps2types.h"
#include "engine/graphics/gs_vram.h"

extern void gs_vram_list_insert_after(GsVramNode *node, GsVramNode *new_node); /* func_0012AD20 */
extern GsVramNode *gs_vram_node_get(GsVramAlloc *alloc); /* func_0012AC00 */

/**
 * gs_vram_init - set up a free-list block allocator over units [base_offset, end_unit).
 * Links the 64 nodes of the pool into a circular list, empties the used list and creates ONE free block of
 * (end_unit - base_offset) units at offset 0; gs_vram_alloc then returns offset + base_offset.
 * Run by the two init paths (00165260, 001CFEB0).
 * @orig func_0012A950
 */
void gs_vram_init(GsVramAlloc *alloc, s32 end_unit, s32 base_offset) {
    s32 i;
    GsVramNode *head;
    GsVramNode *initial_block;

    alloc->base_offset = base_offset;
    alloc->total_free = end_unit - base_offset;

    head = &alloc->nodes[0];
    alloc->node_pool = head;
    head->next = head;
    head->prev = head;

    for (i = 1; i < GS_VRAM_NODES; i++) {
        gs_vram_list_insert_after(alloc->node_pool, &alloc->nodes[i]);
    }

    alloc->used_list = 0;
    initial_block = gs_vram_node_get(alloc);
    initial_block->size = alloc->total_free;
    initial_block->offset = 0;
    alloc->free_list = initial_block;
}
