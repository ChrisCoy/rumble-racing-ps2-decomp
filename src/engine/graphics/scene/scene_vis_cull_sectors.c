/* @orig func_0016F2A0 0x0016F2A0 */
#include "ps2types.h"

/* Callee declarations */
extern u32 frustum_test_sphere_world(void *, void *, f32 *, f32, u32);

/* Global variables */
extern f32 D_001F08CC;
extern u32 D_001F4B1C;

struct ItemSub {
    u8 pad[0x58];
    f32 offset;
};

struct Item {
    f32 pos[4];
    struct ItemSub *sub;
};

struct Entry {
    f32 val;
    u8 flags;
    u8 pad[3];
};

struct ListHeader {
    struct Entry entries[1];
    /* at offset 0x80c: */
    /* s32 count; */
};

struct Container {
    u8 pad[0x18];
    struct Item **items;
};

struct Context {
    u8 pad[0xc];
    struct Container *container;
};

struct Target {
    u8 pad[0x2f0];
    f32 pos[4];
};

/*
 * func_0016F2A0
 *
 * Iterates through a list of entries and associated items, computes distances or
 * tests conditions using func_0012D050, updates entry values/flags, and applies
 * adjustments/scaling based on global parameters.
 */
void scene_vis_cull_sectors(f32 max_dist_sq, struct ListHeader *list, struct Target *target, struct Context *ctx) {
    s32 count;
    s32 i;
    s32 valid_count;
    f32 sum;
    f32 max_val;
    struct Container *container;

    container = ctx->container;
    max_val = 0.0f;
    valid_count = 0;
    sum = 0.0f;
    i = 0;

    count = *(s32 *)((u8 *)list + 0x80c);
    for (; i < count; i++) {
        struct Entry *entry = &list->entries[i];

        if (entry->flags != 1) {
            continue;
        }

        struct Item *item = container->items[i];

        if (max_dist_sq != 0.0f) {
            f32 dx = target->pos[0] - item->pos[0];
            f32 dy = target->pos[1] - item->pos[1];
            f32 dz = target->pos[2] - item->pos[2];
            f32 dist_sq = dx * dx + dy * dy + dz * dz;

            if (dist_sq > max_dist_sq) {
                continue;
            }
        }

        f32 out_f;
        u32 res = frustum_test_sphere_world(item, target, &out_f, 1.0f, 0);
        out_f += item->sub->offset;
        entry->val = out_f;

        u8 code = (u8)res;
        if (code == 1) {
            continue;
        }

        if (out_f < 0.0f) {
            out_f = 0.0f;
        }

        if (out_f > max_val) {
            max_val = out_f;
        }

        valid_count++;
        sum += out_f;

        if (code == 2) {
            entry->flags |= 2;
            u32 res2 = frustum_test_sphere_world(item, target, NULL, 1.0f, 2);
            if ((u8)res2 == 2) {
                entry->flags |= 4;
            }
        } else if (code == 3) {
            entry->flags |= 6;
        } else if (code == 0) {
            entry->flags |= 2;
        }
    }

    f32 factor = D_001F08CC;
    if (D_001F4B1C >= 0x5b) {
        u32 diff;
        if (D_001F4B1C < 0x65) {
            diff = D_001F4B1C - 0x5a;
        } else {
            diff = 0x64 - 0x5a; /* 10 */
        }
        f32 calc = (f32)diff * 0.05f;
        if (calc > factor) {
            factor = calc;
        }
    }

    if (factor <= 0.0f) {
        return;
    }

    f32 avg = sum / (f32)valid_count;
    f32 adj = max_val - factor * (max_val - avg);

    if (factor >= 0.25f) {
        f32 f = factor - 0.25f;
        if (f > 0.75f) {
            f = 0.75f;
        }
        f *= 1.3333334f;
        max_val = max_val * (1.0f - f) + adj * f;
    }

    if (max_val < 50.0f) {
        max_val = 50.0f;
    }

    if (adj < 40.0f) {
        adj = 40.0f;
    }

    count = *(s32 *)((u8 *)list + 0x80c);
    for (i = 0; i < count; i++) {
        struct Entry *entry = &list->entries[i];

        if ((entry->flags & 2) == 0) {
            continue;
        }

        if (entry->val > max_val) {
            entry->flags &= 0xf9; /* ~6: clear bits 1 & 2, preserve bit 0 */
        } else if (entry->val > adj) {
            entry->flags |= 8;
        }
    }
}
