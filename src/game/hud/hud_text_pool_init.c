/* @orig func_001D5960 0x001D5960 */
#include "ps2types.h"

/* Callee declarations */
extern void *heap_alloc(s32 size, s32 align, s32 flags);

struct Node {
    struct Node *prev;
    struct Node *next;
    u8 pad[0xbc]; /* Total stride is 0xc0 bytes (0x30 32-bit words) */
};

struct Manager {
    struct Node *head;
    struct Node *tail;
    struct Node *curr;
    s32 capacity;
    s32 used;
    s32 max;
};

/*
 * func_001D5960:
 * Initializes a pool / doubly-linked list of 50 (0x32) nodes.
 * Allocates 0x2580 (9600 = 50 * 0xC0) bytes and links each node in sequence.
 */
void hud_text_pool_init(struct Manager *mgr) {
    struct Node *node;
    s32 i;

    mgr->capacity = 0x32;
    mgr->head = (struct Node *)heap_alloc(0x2580, 2, 0x10);
    mgr->tail = NULL;
    mgr->curr = NULL;

    node = mgr->head;
    for (i = 0; i < 0x32; i++) {
        node->prev = node;
        node->next = node;
        if (mgr->curr != NULL) {
            node->prev = mgr->curr;
            node->next = mgr->curr->next;
            if (mgr->curr->next != NULL) {
                mgr->curr->next->prev = node;
            }
            mgr->curr->next = node;
        }
        mgr->curr = node;
        node = (struct Node *)((u8 *)node + 0xc0);
    }

    mgr->max = 0x32;
    mgr->used = 0;
}
