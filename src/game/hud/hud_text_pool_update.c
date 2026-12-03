/* @orig func_001D5840 0x001D5840 */
#include "ps2types.h"

/*
 * Struct definitions inferred from disassembly and Ghidra output:
 * Doubly linked list node:
 *   offset 0x00: next
 *   offset 0x04: prev
 *
 * Container / List Manager struct:
 *   offset 0x04: head / current node
 *   offset 0x08: secondary list head
 *   offset 0x10: count / active node count
 *   offset 0x14: secondary count
 */

struct ListNode {
    struct ListNode *next;
    struct ListNode *prev;
};

struct ListManager {
    u32 pad0;
    struct ListNode *head;
    struct ListNode *alt_head;
    u32 padC;
    s32 count;
    s32 alt_count;
};

extern u32 hud_text_node_update(struct ListManager *mgr, struct ListNode *node, f32 arg0);

/*
 * func_001D5840
 * Iterates through a circular doubly linked list (or list of nodes),
 * calling func_001D5780 for each element. If func_001D5780 returns non-zero,
 * the node is unlinked from the primary list and inserted into an alternate list.
 */
void hud_text_pool_update(f32 param_1, struct ListManager *mgr) {
    s32 remaining = mgr->count;
    struct ListNode *node = mgr->head;

    if (remaining <= 0) {
        return;
    }

    do {
        u32 should_move = hud_text_node_update( mgr, node, param_1);
        struct ListNode *next = node->next;

        if ((u8)should_move != 0) {
            if (node == next) {
                mgr->head = NULL;
            } else {
                if (mgr->head == node) {
                    mgr->head = next;
                }
                node->prev->next = node->next;
                node->next->prev = node->prev;
                node->prev = node;
                node->next = node;
            }

            mgr->count--;

            if (mgr->alt_head != NULL) {
                node->next = mgr->alt_head;
                node->prev = mgr->alt_head->prev;
                if (mgr->alt_head->prev != NULL) {
                    mgr->alt_head->prev->next = node;
                }
                mgr->alt_head->prev = node;
            }
            mgr->alt_head = node;
            mgr->alt_count++;
        }

        node = next;
        remaining--;
    } while (remaining > 0);
}
