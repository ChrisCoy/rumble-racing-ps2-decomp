/* @orig func_001CF6E0 0x001CF6E0 */
#include "ps2types.h"

extern void decal_pool_evict_oldest(void *pool); /* func_001CF610 */

#define DECAL_POOL_CAPACITY 30

typedef struct DecalStrip {
    u8 pad[0x1320];
    struct DecalStrip *next;  /* 0x1320 */
    struct DecalStrip *prev;  /* 0x1324 */
    u32 quad_count;           /* 0x1328 */
    u8 pad2[4];               /* total size 0x1330 */
} DecalStrip;

typedef struct DecalPool {
    DecalStrip strips[DECAL_POOL_CAPACITY]; /* 30 * 0x1330 = 0x23FA0 */
    u8 pad_23fa0[0xC];
    s32 count;                              /* 0x23FAC */
    s32 oldest_idx;                         /* 0x23FB0 */
    s32 alloc_idx;                          /* 0x23FB4 */
} DecalPool;

/*
 * decal_pool_alloc_strip (@orig func_001CF6E0)
 *
 * Allocates the next decal strip slot from the 30-entry ring buffer, evicting
 * the oldest strip first if 29 slots are already in use. Initializes the strip
 * as a self-linked empty node with quad_count = 0.
 */
DecalStrip *decal_pool_alloc_strip(DecalPool *pool)
{
    DecalStrip *strip;
    s32 idx;

    if (pool->count == (DECAL_POOL_CAPACITY - 1)) {
        decal_pool_evict_oldest(pool);
    }

    idx = pool->alloc_idx;
    strip = &pool->strips[idx];
    pool->alloc_idx = idx + 1;

    if (pool->alloc_idx == DECAL_POOL_CAPACITY) {
        pool->alloc_idx = 0;
    }

    pool->count++;

    strip->prev = strip;
    strip->next = strip;
    strip->quad_count = 0;
    return strip;
}
