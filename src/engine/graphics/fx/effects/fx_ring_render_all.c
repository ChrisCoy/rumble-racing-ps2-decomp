/* @orig func_001B9A20 0x001B9A20 */
#include "ps2types.h"

/*
 * Traverses a singly-linked list whose head pointer is stored in global D_000033D4
 * (accessed via $gp relative in original binary, resolved as a global symbol).
 * Calls func_001B9840 on each node in the list. Each node has its `next` pointer
 * as its first member (offset 0).
 */

struct Node {
    struct Node *next;
};

extern struct Node *D_000033D4;
extern void fx_ring_emit_billboards(struct Node *node);

void fx_ring_render_all(void) {
    struct Node *curr = D_000033D4;

    while (curr != NULL) {
        fx_ring_emit_billboards(curr);
        curr = curr->next;
    }
}
