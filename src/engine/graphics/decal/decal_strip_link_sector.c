/* @orig func_001CF910 0x001CF910 */
#include "ps2types.h"
/* Tail-call thunk: keep frameless jump to match original stack depth. */
#pragma GCC optimize ("optimize-sibling-calls")

typedef struct DecalStripNode {
    u8                      _pad_00[0x1320];
    struct DecalStripNode  *prev;   /* 0x1320 */
    struct DecalStripNode  *next;   /* 0x1324 */
    u8                      _pad_1328[0x4];
    struct DecalStripNode **bucket; /* 0x132C */
} DecalStripNode;

typedef struct DecalPoolLinkView {
    u8              _pad_00[0x23fa8];
    DecalStripNode *cur_strip; /* 0x23FA8 */
} DecalPoolLinkView;

extern DecalStripNode **D_FFFFC43C; /* sector bucket table ($gp-0x3BC4) */
extern void *decal_pool_begin_strip(DecalPoolLinkView *pool);

/* Inserts the pool's current decal strip into sector bucket `sector_idx` and advances the pool cursor. */
void *decal_strip_link_sector(DecalPoolLinkView *pool, s32 sector_idx) {
    DecalStripNode *strip = pool->cur_strip;
    DecalStripNode **bucket = &D_FFFFC43C[sector_idx];

    strip->bucket = bucket;
    if (*bucket != NULL) {
        strip->prev = *bucket;
        strip->next = (*bucket)->next;
        if ((*bucket)->next != NULL) {
            (*bucket)->next->prev = strip;
        }
        (*bucket)->next = strip;
    }
    *bucket = strip;
    return decal_pool_begin_strip(pool);
}
