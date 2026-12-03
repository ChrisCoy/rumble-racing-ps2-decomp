/* @orig func_0012AB90 0x0012AB90 */
#include "ps2types.h"
#include "engine/graphics/gs_vram.h"

/**
 * gs_vram_largest_free - size of the largest free block, 0 when nothing is free (total_free == 0).
 * gs_vram_alloc_texture compares allocators with it.
 * The original moves registers with R5900 MMI instructions (paddw $x, $y, $zero); plain moves in C.
 * @orig func_0012AB90
 */
s32 gs_vram_largest_free(GsVramAlloc *alloc) {
    GsVramNode *start;
    GsVramNode *best;
    GsVramNode *curr;
    if (alloc->total_free != 0) {
        start = alloc->free_list;
        best = start;
        curr = start;
        do {
            if (best->size < curr->size) {
                best = curr;
            }
            curr = curr->next;
        } while (curr != start);
        return best->size;
    }
    return 0;
}
