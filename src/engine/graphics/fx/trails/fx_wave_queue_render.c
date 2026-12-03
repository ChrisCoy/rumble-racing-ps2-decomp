/* @orig func_001D7850 0x001D7850 */
#include "ps2types.h"

/* 128-bit vector type representing the quadword copied via R5900 lq/sq */
typedef struct {
    u64 lo;
    u64 hi;
} Vec128;

struct SubTarget {
    u8 pad_00[0x30];
    Vec128 vec;             /* 0x30 */
};

struct Target {
    u8 pad_00[0x10];
    Vec128 vec;             /* 0x10 */
    u32 flags;              /* 0x20 */
    f32 val_24;             /* 0x24 */
    f32 val_28;             /* 0x28 */
    f32 val_2c;             /* 0x2c */
    u32 val_30;             /* 0x30 */
    u8 pad_34[0x0c];
    struct SubTarget *sub;  /* 0x40 */
};

struct Entry {
    Vec128 vec;             /* 0x00 (copied with lq/sq) */
    u32 val_10;             /* 0x10 */
    u32 val_14;             /* 0x14 */
    f32 val_18;             /* 0x18 */
    f32 val_1c;             /* 0x1c */
    u32 val_20;             /* 0x20 */
    u8 val_24;              /* 0x24 */
    u8 val_25;              /* 0x25 */
    u8 val_26;              /* 0x26 */
    u8 pad_27[9];           /* 0x27 - 0x30 (stride: 48 bytes) */
};

struct Container {
    struct Entry entries[160]; /* 0x0000 - 0x1E00 */
    s32 count;                 /* 0x1E00 */
};

extern struct Container *D_000033a0;

/*
 * Appends one or two 48-byte records to the global container buffer based on
 * target flags. Copies a 128-bit quadword vector (via R5900 lq/sq) from either
 * target->vec or target->sub->vec into each allocated entry.
 */
void fx_wave_queue_render(struct Target *target) {
    const Vec128 *vec;
    struct Container *container;
    s32 count;
    struct Entry *entry;

    if (target->sub == NULL) {
        vec = &target->vec;
    } else {
        vec = &target->sub->vec;
    }

    if (target->flags & 1) {
        container = D_000033a0;
        count = container->count;
        if (count < 160) {
            container->count = count + 1;
            entry = &container->entries[count];
            entry->val_10 = 0;
            entry->val_14 = target->val_30;
            entry->vec = *vec;
            entry->val_18 = target->val_28;
            entry->val_1c = target->val_24;
            entry->val_20 = 0;
            entry->val_24 = 0;
            entry->val_26 = 1;
            entry->val_25 = 2;
        }
    } else if (target->flags & 2) {
        container = D_000033a0;
        count = container->count;
        if (count < 160) {
            container->count = count + 1;
            entry = &container->entries[count];
            entry->val_10 = 0;
            entry->val_14 = target->val_30;
            entry->vec = *vec;
            entry->val_18 = target->val_28;
            entry->val_1c = target->val_24;
            entry->val_20 = 0;
            entry->val_24 = 0;
            entry->val_26 = 1;
            entry->val_25 = 2;
        }

        container = D_000033a0;
        count = container->count;
        if (count < 160) {
            container->count = count + 1;
            entry = &container->entries[count];
            entry->val_10 = target->val_30;
            entry->val_14 = 0;
            entry->vec = *vec;
            entry->val_18 = target->val_24;
            entry->val_1c = target->val_24 - target->val_2c;
            entry->val_20 = 0;
            entry->val_24 = 0;
            entry->val_26 = 1;
            entry->val_25 = 2;
        }
    }
}
