#include "ps2types.h"

typedef struct FreeListNode {
    struct FreeListNode *next;
} FreeListNode;

typedef struct FreeListPool {
    u32           buffer;      /* +0x00 */
    FreeListNode *active_head; /* +0x04 */
    FreeListNode *free_head;   /* +0x08 */
} FreeListPool;

/* Pops the head node from `pool->free_head` and pushes it onto `pool->active_head`. */
FreeListNode *freelist_pool_alloc(FreeListPool *pool)
{
    FreeListNode *node = pool->free_head;
    if (node != 0) {
        pool->free_head = node->next;
        node->next = pool->active_head;
        pool->active_head = node;
    }
    return node;
}
