/* @orig func_001B9A70 0x001B9A70 */
#include "ps2types.h"

struct Node {
    struct Node *next;
};

extern struct Node *D_001F4AC4;
extern void fx_ring_destroy(struct Node *node);

/*
 * Traverses and frees/processes a linked list starting at D_001F4AC4,
 * calling func_001B94F0 on each element, then sets the head pointer to NULL.
 */
void fx_ring_clear_all(void) {
    struct Node *curr = D_001F4AC4;

    while (curr != NULL) {
        struct Node *next = curr->next;
        fx_ring_destroy(curr);
        curr = next;
    }

    D_001F4AC4 = NULL;
}
