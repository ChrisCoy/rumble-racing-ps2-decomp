#include "ps2types.h"

#define DECAL_POOL_CAPACITY 30

typedef struct DecalStrip {
    u8 pad_0000[0x1320];
    struct DecalStrip *next;       /* 0x1320 */
    struct DecalStrip *prev;       /* 0x1324 */
    u8 pad_1328[4];                /* 0x1328 */
    struct DecalStrip **sector_head; /* 0x132C */
} DecalStrip;

typedef struct DecalPool {
    DecalStrip strips[DECAL_POOL_CAPACITY]; /* 30 * 0x1330 = 0x23FA0 */
    u8 pad_23fa0[12];                       /* pad to 0x23FAC */
    s32 count;                              /* 0x23FAC */
    s32 oldest_idx;                         /* 0x23FB0 */
} DecalPool;

/*
 * decal_pool_evict_oldest (@orig func_001CF610)
 *
 * Unlinks the oldest decal strip from its sector circular doubly linked list,
 * advances the ring-buffer tail index modulo 30, and decrements active count.
 */
void decal_pool_evict_oldest(DecalPool *pool)
{
    DecalStrip *strip = &pool->strips[pool->oldest_idx];

    if (strip == strip->next) {
        *strip->sector_head = NULL;
    } else {
        if (strip == *strip->sector_head) {
            *strip->sector_head = strip->next;
        }
        strip->prev->next = strip->next;
        strip->next->prev = strip->prev;
        strip->prev = strip;
        strip->next = strip;
    }

    pool->oldest_idx++;
    if (pool->oldest_idx == DECAL_POOL_CAPACITY) {
        pool->oldest_idx = 0;
    }
    pool->count--;
}
