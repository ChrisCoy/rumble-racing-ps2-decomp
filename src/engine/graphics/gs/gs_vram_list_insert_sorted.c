/* @orig func_0012AE00 0x0012AE00 */
#include "ps2types.h"
#include "engine/graphics/gs_vram.h"

extern void gs_vram_list_insert_before(GsVramNode *successor, GsVramNode *node); /* func_0012AD50 */

/**
 * gs_vram_list_insert_sorted - insert `node` into the circular list headed at `head`, ascending by offset, and
 * return the head (the node itself when it becomes the first element, or when the list was empty).
 * @orig func_0012AE00
 */
GsVramNode *gs_vram_list_insert_sorted(GsVramNode *head, GsVramNode *node) {
    GsVramNode *curr;
    if (head == NULL) {
        return node;
    }
    curr = head;
    do {
        if (node->offset < curr->offset) {
            gs_vram_list_insert_before(curr, node);
            return (curr == head) ? node : head;
        }
        curr = curr->next;
    } while (curr != head);
    gs_vram_list_insert_before(curr, node);
    return head;
}
