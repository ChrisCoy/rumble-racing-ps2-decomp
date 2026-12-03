/* @orig func_0012ADB0 0x0012ADB0 */
#include "ps2types.h"
#include "engine/graphics/gs_vram.h"

/**
 * gs_vram_list_remove - take `node` out of the circular list headed at `head` and return the new head
 * (the next node when `node` was the head, NULL when it was the only one). The node is left self-linked.
 * @orig func_0012ADB0
 */
GsVramNode *gs_vram_list_remove(GsVramNode *head, GsVramNode *node) {
    GsVramNode *next = node->next;
    if (node == next) {
        head = NULL;
    } else {
        if (node == head) {
            head = next;
        }
        node->prev->next = next;
        node->next->prev = node->prev;
        node->prev = node;
        node->next = node;
    }
    return head;
}
