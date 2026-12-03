/* @orig func_00121760 0x00121760 */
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
 * pool_push - push a node onto the head of a singly-linked free-list pool and increment its count.
 *
 * 2 callers (res_loader_poll, func_0016BBE0).
 * @orig func_00121760
 */
void pool_push(PoolList *pool, PoolNode *node) {
    node->next = pool->head;
    pool->head = node;
    pool->count++;
}
