/* @orig func_0012AD50 0x0012AD50 */
#include "ps2types.h"
#include "engine/graphics/gs_vram.h"

/**
 * gs_vram_list_insert_before - link `node` into the (+0 next, +4 prev) list immediately BEFORE `successor`;
 * a NULL successor is ignored. (The old C named the two fields the other way round and read as "insert after".)
 * @orig func_0012AD50
 */
void gs_vram_list_insert_before(GsVramNode *successor, GsVramNode *node) {
    if (successor != 0) {
        node->next = successor;
        node->prev = successor->prev;
        if (successor->prev != 0) {
            successor->prev->next = node;
        }
        successor->prev = node;
    }
}
