/* @orig func_001CFC50 0x001CFC50 */
#include "ps2types.h"

typedef struct DecalPoolNode {
    u8                    _pad_00[0x23fa0];
    struct DecalPoolNode *next; /* 0x23FA0 */
    struct DecalPoolNode *prev; /* 0x23FA4 */
} DecalPoolNode;

typedef struct DecalSysMgr {
    u8             _pad_00[0x3ec];
    DecalPoolNode *pool_head; /* 0x3EC */
} DecalSysMgr;

extern DecalSysMgr *D_0000C43C; /* $gp-0x3BC4 */
extern void heap_free(u32 ptr);

/* Unlinks a decal strip pool from the global circular pool list and frees it. */
void decal_pool_destroy(DecalPoolNode *pool)
{
    if (pool == pool->next) {
        D_0000C43C->pool_head = NULL;
    } else {
        if (pool == D_0000C43C->pool_head) {
            D_0000C43C->pool_head = pool->next;
        }
        pool->prev->next = pool->next;
        pool->next->prev = pool->prev;
        pool->prev = pool;
        pool->next = pool;
    }
    heap_free((u32)pool);
}
