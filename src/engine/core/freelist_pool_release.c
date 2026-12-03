#include "ps2types.h"

typedef struct FreeListNode {
    struct FreeListNode *next;
} FreeListNode;

typedef struct FreeListPool {
    u32           buffer;      /* +0x00 */
    FreeListNode *active_head; /* +0x04 */
    FreeListNode *free_head;   /* +0x08 */
} FreeListPool;

/* Unlinks `node` (following `prev`) from `pool->active_head` and pushes it onto `pool->free_head`. */
void freelist_pool_release(FreeListPool *pool, FreeListNode *prev, FreeListNode *node)
{
    if (prev != 0) {
        prev->next = node->next;
    } else {
        pool->active_head = node->next;
    }
    node->next = pool->free_head;
    pool->free_head = node;
}
