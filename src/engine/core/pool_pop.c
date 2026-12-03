/* @orig func_00121730 0x00121730 */
#include "ps2types.h"

typedef struct PoolNode {
    struct PoolNode *next;
} PoolNode;

typedef struct PoolList {
    u8 pad_00[0x0A];
    u16 count;            /* 0x0A */
    PoolNode *head;       /* 0x0C */
} PoolList;

/**
 * pool_pop - pop the head node from a singly-linked free-list pool and decrement its count.
 *
 * Returns NULL if the pool is empty.
 * 3 callers (res_ready_enqueue, func_0016BB60, func_001ADE90).
 * @orig func_00121730
 */
PoolNode *pool_pop(PoolList *pool) {
    PoolNode *head = pool->head;
    if (head != 0) {
        pool->head = head->next;
        pool->count--;
    }
    return head;
}
