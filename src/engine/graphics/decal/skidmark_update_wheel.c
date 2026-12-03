/* @orig func_0015EEE0 0x0015EEE0 */
#include "ps2types.h"

/* Forward declarations */
typedef struct Struct_88 {
    u8 pad[0x30];
} Struct_88;

/* 26-byte (0x1A) record; the clear loop zeroes u16s at +8 + i*4 (i<5). */
typedef struct Item_8C {
    s16 field_0;
    s16 field_2;
    u8 flags;
    u8 type;
} Item_8C;
#define ITEM(ctx, i) ((Item_8C *)((u8 *)(ctx)->arr_8c + (s32)(i) * 26))
#define ITEM_SUB(it, k) (*(u16 *)((u8 *)(it) + 8 + (k) * 4))

typedef struct Context {
    u8 pad0[0x10];
    f32 pos[4];        /* 0x10 */
    f32 dir[4];        /* 0x20 */
    u8 pad30[0x20];
    f32 current[4];    /* 0x50 */
    f32 target[4];     /* 0x60 */
    s16 field_70;      /* 0x70 */
    s16 field_72;      /* 0x72 */
    s16 field_74;      /* 0x74 */
    u16 pad76;
    s32 max_index1;    /* 0x78 */
    s32 max_index2;    /* 0x7C */
    f32 step_size;     /* 0x80 */
    u32 pad84;
    Struct_88 *arr_88; /* 0x88 */
    Item_8C *arr_8c;   /* 0x8C */
} Context;

typedef struct TableEntry {
    f32 val0;
    f32 val4;
} TableEntry;

extern TableEntry D_00009450[]; /* gp - 0x6bb0 */

extern u8 skidmark_point_in_bounds(Struct_88 *param1, f32 param2, f32 param3); /* func_0015EA90 */
extern void skidmark_append_quad(Context *ctx, f32 *pos, f32 *dir, f32 *step); /* func_0015EC90 */

/*
 * func_0015EEE0
 * Updates path/trajectory points and steps through active items in circular buffer.
 */
void skidmark_update_wheel(f32 arg0, Context *ctx, s32 flag) {
    f32 diff[4] __attribute__((aligned(16)));
    f32 step[4] __attribute__((aligned(16)));
    f32 next_pos[4] __attribute__((aligned(16)));
    f32 dir[4] __attribute__((aligned(16)));
    f32 dist;
    s16 idx;
    Item_8C *item;

    if (flag != 0) {
        s32 idx72 = (s32)ctx->field_72;
        if ((ITEM(ctx, idx72)->flags & 1) != 0) {
            ctx->target[0] = ctx->pos[0];
            ctx->target[1] = ctx->pos[1];
            ctx->target[2] = ctx->pos[2];
            ctx->target[3] = ctx->pos[3];

            diff[0] = ctx->pos[0] - ctx->current[0];
            diff[1] = ctx->pos[1] - ctx->current[1];
            diff[2] = ctx->pos[2] - ctx->current[2];
            diff[3] = ctx->pos[3] - ctx->current[3];

            dist = __builtin_sqrtf((diff[2] * diff[2] + (diff[0] * diff[0] + diff[1] * diff[1])) + diff[3] * diff[3]);

            if (dist > 1.0e-6f) {
                f32 inv_dist = 1.0f / dist;
                diff[0] *= inv_dist;
                diff[1] *= inv_dist;
                diff[2] *= inv_dist;
                diff[3] *= inv_dist;
            }

            if (dist > ctx->step_size) {
                step[0] = diff[0] * ctx->step_size;
                step[1] = diff[1] * ctx->step_size;
                step[2] = diff[2] * ctx->step_size;
                step[3] = diff[3] * ctx->step_size;

                next_pos[0] = ctx->current[0];
                next_pos[1] = ctx->current[1];
                next_pos[2] = ctx->current[2];
                next_pos[3] = ctx->current[3];

                dir[0] = ctx->dir[0];
                dir[1] = ctx->dir[1];
                dir[2] = ctx->dir[2];
                dir[3] = ctx->dir[3];

                do {
                    next_pos[0] += step[0];
                    next_pos[1] += step[1];
                    next_pos[2] += step[2];
                    next_pos[3] += step[3];

                    skidmark_append_quad(ctx, next_pos, dir, diff);
                    dist -= ctx->step_size;
                } while (dist > ctx->step_size);

                ctx->current[0] = next_pos[0];
                ctx->current[1] = next_pos[1];
                ctx->current[2] = next_pos[2];
                ctx->current[3] = next_pos[3];
            }
        }
    }

    idx = ctx->field_74;
    item = ITEM(ctx, idx);

    while ((item->flags & 1) != 0) {
        TableEntry *tbl = (TableEntry *)((u8 *)D_00009450 + item->type * 8);

        if (tbl->val4 != 0.0f) {
            s16 cur_t1 = item->field_0;
            s16 end_t2 = (item->flags & 2) ? (item->field_2 < ctx->max_index1 - 1 ? item->field_2 + 1 : 0) : ctx->field_70;
            s32 count = 0;

            do {
                if (skidmark_point_in_bounds(&ctx->arr_88[cur_t1], tbl->val4, arg0) == 1) {
                    count++;
                }
                cur_t1 = (cur_t1 < ctx->max_index1 - 1) ? cur_t1 + 1 : 0;
            } while (cur_t1 != end_t2);

            if (count >= 2) {
                item->field_0 = (item->field_0 < ctx->max_index1 - 1) ? item->field_0 + 1 : 0;
                if (item->field_0 == item->field_2) {
                    s16 scan = ctx->field_74;
                    while (scan != idx) {
                        Item_8C *scan_item = ITEM(ctx, scan);
                        scan_item->field_2 = -1;
                        scan_item->field_0 = -1;
                        scan_item->flags = 0;
                        for (s32 i = 0; i < 5; i++) {
                            ITEM_SUB(scan_item, i) = 0;
                        }
                        scan = (scan < ctx->max_index2 - 1) ? scan + 1 : 0;
                    }

                    item->field_2 = -1;
                    item->field_0 = -1;
                    item->flags = 0;
                    for (s32 i = 0; i < 5; i++) {
                        ITEM_SUB(item, i) = 0;
                    }

                    if (ctx->field_74 == ctx->field_72) {
                        s16 next_idx = (idx < ctx->max_index2 - 1) ? idx + 1 : 0;
                        ctx->field_72 = next_idx;
                        ctx->field_74 = next_idx;
                    } else {
                        ctx->field_74 = (idx < ctx->max_index2 - 1) ? idx + 1 : 0;
                    }
                }
            }
        }

        idx = (idx < ctx->max_index2 - 1) ? idx + 1 : 0;
        item = ITEM(ctx, idx);
        if (idx == ctx->field_74) {
            break;
        }
    }
}
