/* @orig func_0012AD20 0x0012AD20 */
#include "ps2types.h"
#include "engine/graphics/gs_vram.h"

/**
 * gs_vram_list_insert_after - link new_node into the (+0 next, +4 prev) list right after node; a NULL node is ignored.
 * @orig func_0012AD20
 */
void gs_vram_list_insert_after(GsVramNode *node, GsVramNode *new_node)
{
    if (node != 0) {
        new_node->next = node->next;
        new_node->prev = node;
        if (node->next != 0) {
            node->next->prev = new_node;
        }
        node->next = new_node;
    }
}
