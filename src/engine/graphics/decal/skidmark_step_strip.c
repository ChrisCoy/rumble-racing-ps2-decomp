/* @orig func_0015F380 0x0015F380 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern void skidmark_append_quad(void *obj, void *vec1, void *vec2, void *dir); /* func_0015EC90 */
extern void skidmark_begin_strip(void *obj); /* func_0015EDA0 */

typedef struct Vector4 {
    f32 x, y, z, w;
} Vector4;

typedef struct TargetItem {
    s16 field_0;      /* 0x00 */
    s16 count;        /* 0x02 */
    u8  flags;        /* 0x04 */
    u8  pad5;         /* 0x05 */
    struct {
        u16 id;       /* offset +6 */
        s16 timer;    /* offset +8 */
    } entries[5];     /* 5 entries of 4 bytes each = 20 bytes; total size = 26 (or 0x1A) */
} TargetItem;

/*
 * func_0015F380:
 * Updates target state based on positional difference with a reference point (param_2).
 * Computes vector difference, checks distance threshold (64.0), and updates target item slots
 * or normalizes direction vector and calls state handler callbacks func_0015EC90(obj, pos, vec2, &dir) / func_0015EDA0.
 */
void skidmark_step_strip(u8 *obj, Vector4 *pos, Vector4 *vec2)
{
    Vector4 diff;
    f32 len_sq;
    f32 inv_len;
    s32 i;
    s16 item_idx = *(s16 *)(obj + 0x72);
    /* index calculation: (item_idx * 12 + item_idx) * 2 = item_idx * 26 */
    TargetItem *item = (TargetItem *)(*(u8 **)(obj + 0x8C) + item_idx * 26);
    Vector4 *obj_pos = (Vector4 *)(obj + 0x50);
    Vector4 *obj_pos2 = (Vector4 *)(obj + 0x60);

    /* diff = *pos - obj->pos */
    diff.x = pos->x - obj_pos->x;
    diff.y = pos->y - obj_pos->y;
    diff.z = pos->z - obj_pos->z;
    diff.w = pos->w - obj_pos->w;

    *obj_pos = *pos;
    *obj_pos2 = *pos;

    if (item->flags & 2) {
        return;
    }

    if (item->field_0 == -1) {
        return;
    }

    if (__builtin_fabsf(diff.x) < 64.0f &&
        __builtin_fabsf(diff.y) < 64.0f &&
        __builtin_fabsf(diff.z) < 64.0f) {

        if ((item->flags & 4) == 0) {
            item->count = -1;
            item->field_0 = -1;
            item->flags = 0;
            for (i = 0; i < 5; i++) {
                item->entries[i].timer = 0;
            }
            return;
        }

        {
            s16 cur = *(s16 *)(obj + 0x70);
            if (cur != 0) {
                item->count = cur - 1;
            } else {
                item->count = (s16)(*(s32 *)(obj + 0x78) - 1);
            }
        }

        for (i = 0; i < 5; i++) {
            if (item->entries[i].timer > 0) {
                s16 cur_val = *(s16 *)(obj + 0x70);
                u8 *base = *(u8 **)(obj + 0x88);
                u16 ref_id = *(u16 *)(base + cur_val * 0x30 + 0x28);
                if (item->entries[i].id == ref_id) {
                    item->entries[i].timer--;
                }
                item->flags |= 2;
                skidmark_begin_strip(obj);
                return;
            }
        }

        item->flags |= 2;
        skidmark_begin_strip(obj);
        return;
    }

    /* Vector normalization using VU0/COP2 macro simulation */
    len_sq = diff.x * diff.x + diff.y * diff.y + diff.z * diff.z;
    if (len_sq > 0.0f) {
        inv_len = 1.0f / __builtin_sqrtf(len_sq);
        diff.x *= inv_len;
        diff.y *= inv_len;
        diff.z *= inv_len;
    }

    item->count = *(s16 *)(obj + 0x70);
    skidmark_append_quad(obj, pos, vec2, &diff); /* $a1=pos, $a2=vec2 (passed through), $a3=&diff */

    item->flags |= 2;
    skidmark_begin_strip(obj);
}
