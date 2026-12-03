/* @orig func_001C2CE0 0x001C2CE0 */
#include "ps2types.h"

/*
 * Traverses a singly-linked list whose head pointer is at 0x34a4($gp).
 * For each node whose flags word (at offset +4) has bit 31 set (0x80000000):
 *   - unlinks the node from the list (updating either the predecessor's next pointer or the head pointer)
 *   - calls func_001C2A50(node) to process/free it
 * Nodes without bit 31 set are retained, and traversal advances.
 */

struct Node {
    struct Node *next;
    u32 flags;
};

extern struct Node *D_001F4B94;
extern void debris_free(struct Node *node);

void debris_sweep_dead(void) {
    register struct Node *curr = D_001F4B94;
    register struct Node *prev = (struct Node *)0;
    register struct Node *next;

    if (curr == (struct Node *)0) {
        return;
    }

    do {
        if ((s32)curr->flags < 0) {
            next = curr->next;
            if (prev != (struct Node *)0) {
                prev->next = next;
            } else {
                D_001F4B94 = next;
            }
            debris_free(curr);
        } else {
            next = curr->next;
            prev = curr;
        }
        curr = next;
    } while (curr != (struct Node *)0);
}
