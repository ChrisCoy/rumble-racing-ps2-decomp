/* @orig func_00162290 0x00162290 */
#include "ps2types.h"

/*
 * func_00162290
 *
 * Iterates through items in param_1 (count at offset 0x80c, stride 8).
 * For each item whose flag (byte at 0x4) has bit 1 set, iterates through
 * sub-items from a linked structure (count at offset 0x39, stride 0x20 in sub-array).
 * Allocates/records into a pool (max 0xa0 items, 0x30 bytes each) and inserts
 * into a hash table / linked list bucket at offset 0x57e40 (360000).
 */

typedef struct SubItem {
    u8 pad0[0xc];
    f32 float_c;      /* 0x0c */
    u32 word_10;      /* 0x10 */
    u32 word_14;      /* 0x14 */
    u8 byte_18;       /* 0x18 */
    u8 pad19[3];
    s32 index_1c;     /* 0x1c */
} SubItem;

typedef struct PoolEntry {
    u8 pad0[0x10];
    u32 field_10;     /* 0x10 */
    u32 field_14;     /* 0x14 */
    f32 field_18;     /* 0x18 */
    u32 field_1c;     /* 0x1c */
    u32 field_20;     /* 0x20 */
    u8 field_24;      /* 0x24 */
    u8 field_25;      /* 0x25 */
    u8 field_26;      /* 0x26 */
    u8 pad27[9];      /* total size 0x30 */
} PoolEntry;

typedef struct PoolHeader {
    PoolEntry entries[160];  /* 0x0000 .. 0x1e00 (160 * 0x30 = 0x1e00) */
    s32 count;               /* 0x1e00 */
} PoolHeader;

typedef struct Context2 {
    u8 pad0[0xc];
    SubItem *sub_items;      /* 0x0c */
    u8 pad10[0x29];
    u8 sub_count;            /* 0x39 */
    u8 pad3a[6];             /* stride 0x40 */
} Context2;

typedef struct TableNode {
    u8 pad0[0x2c0];
    struct TableNode *next;  /* 0x2c0 */
} TableNode;

typedef struct TableManager {
    u8 pad0[8];
    u8 *base;                /* 0x08 */
} TableManager;

typedef struct Context1Item {
    u8 pad0[4];
    u8 flags;                /* 0x04 */
    u8 pad5[3];              /* stride 8 */
} Context1Item;

typedef struct Context1 {
    Context1Item items[1];
    /* at 0x80c is count */
} Context1;

extern struct {
    u8 pad0[0x14];
    Context2 *ctx2;
} *D_001F1EBC;

extern PoolHeader *volatile D_001F4A90;   /* volatile: re-read inside the loop like the original (GCC hoisted it) */
extern TableManager *volatile D_001ED8E8;

void track_collect_visible_lights(Context1 *ctx1)
{
    Context2 *ctx2 = D_001F1EBC->ctx2;
    s32 outer_count = *(s32 *)((u8 *)ctx1 + 0x80c);
    Context1Item *item1 = ctx1->items;

    for (; outer_count > 0; outer_count--, ctx2++, item1++) {
        if ((item1->flags & 2) != 0) {
            s32 inner_count = ctx2->sub_count;
            SubItem *sub = ctx2->sub_items;

            for (; inner_count > 0; inner_count--, sub++) {
                u8 b_18 = sub->byte_18;
                f32 f_0c = sub->float_c;
                u32 w_14 = sub->word_14;
                u32 w_10 = sub->word_10;
                PoolHeader *pool = D_001F4A90;

                if (pool->count < 0xa0) {
                    s32 idx = pool->count;
                    pool->count = idx + 1;

                    PoolEntry *entry = &pool->entries[idx];
                    /* 128-bit copy of the sub-item header (lq/sq) */
                    *(u128 *)entry = *(u128 *)sub;
                    entry->field_10 = w_10;
                    entry->field_14 = w_14;
                    entry->field_18 = f_0c;
                    entry->field_1c = 0;
                    entry->field_20 = 0;
                    entry->field_24 = 0;
                    entry->field_26 = 0;
                    entry->field_25 = (u8)(b_18 + 0x80);
                }

                s32 idx_1c = sub->index_1c;
                /* idx_1c * 0x2d0 = (idx_1c * 15) * 48 = (idx_1c * 15) * 3 * 16 */
                s32 offset = (idx_1c * 15 * 3) << 4;
                u8 *base = D_001ED8E8->base;
                TableNode *node = (TableNode *)(base + offset);
                TableNode **head = (TableNode **)(base + 0x57e40);

                node->next = *head;
                *head = node;
            }
        }
    }
}
