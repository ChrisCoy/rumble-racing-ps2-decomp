/* @orig func_001586B0 0x001586B0 */
#include "ps2types.h"

/*
 * func_001586B0
 *
 * Updates object state and calls func_00154B20 based on indexed data from D_001F1CA8.
 * Computes vector transformations using COP2 / VU0 vector operations or clears the state,
 * and updates state fields from index table D_001F1CAC.
 */

typedef struct Vector4 {
    f32 x, y, z, w;
} Vector4;

typedef struct StateData {
    void *target;          /* 0x00 */
    f32 pad04[3];         /* 0x04 - 0x0C */
    f32 val10;            /* 0x10 */
    f32 val14;            /* 0x14 */
    f32 val18;            /* 0x18 */
    f32 val1C;            /* 0x1C */
    u8 pad20[0x10];       /* 0x20 */
    Vector4 vec30;        /* 0x30 */
    s32 index;            /* 0x40 */
} StateData;

typedef struct Matrix4x4 {
    Vector4 row[4];
} Matrix4x4;

typedef struct EntryA {
    Matrix4x4 mat;        /* 0x00 - 0x3F */
} EntryA;

/* 20-byte (0x14) entry table at gp+0x5B0 (0x001F1CA0) */
typedef struct Table5B0 {
    void *unk00;          /* +0x00 (gp+0x5B0) */
    void *unk04;          /* +0x04 (gp+0x5B4) */
    EntryA *entryA;       /* +0x08 (gp+0x5B8) */
    Vector4 *vec;         /* +0x0C (gp+0x5BC) */
    u32 unk10;            /* +0x10 (gp+0x5C0) */
} Table5B0;
_Static_assert(sizeof(Table5B0) == 0x14, "Table5B0 size");

extern void camera_update_pos(u8 *obj, const u32 *src);

void cam_rig_fixed_update(StateData *state) {
    Table5B0 *tbl = (Table5B0 *)(ps2_gp + 0x5B0);
    void *obj = state->target;
    if (obj != NULL) {
        s32 idx = state->index;
        EntryA *entry = tbl[idx].entryA;
        if (entry != NULL) {
            u128 *dst = (u128 *)((u8 *)obj + 0x2C0);
            u128 *src = (u128 *)entry;

            dst[0] = src[0];
            dst[1] = src[1];
            dst[2] = src[2];

            /* VU0 / COP2 vector multiply-add: r3 + r1 * 0.03125f + r2 * 0.0625f */
            f32 dst20[4] __attribute__((aligned(16))); /* original: local vec at sp+0x20 */
            {
                EntryA *e3 = tbl[state->index].entryA;
                const f32 *r3 = (const f32 *)((const u8 *)e3 + 0x30);
                EntryA *e1 = tbl[state->index].entryA;
                const f32 *r1 = (const f32 *)((const u8 *)e1 + 0x10);
                EntryA *e2 = tbl[state->index].entryA;
                const f32 *r2 = (const f32 *)((const u8 *)e2 + 0x20);
                for (int k = 0; k < 4; k++) {
                    f32 v = r3[k] + r1[k] * 0.03125f;
                    dst20[k] = v + r2[k] * 0.0625f;
                }
            }

            camera_update_pos((u8 *)state->target, (const u32 *)dst20);

            idx = state->index;
            Vector4 *vecEntry = tbl[idx].vec;
            *(u128 *)&state->vec30 = *(u128 *)vecEntry;

            state->val14 = state->val10;
            state->val1C = state->val18;
            return;
        }
    }

    *(u128 *)&state->vec30 = (u128){0, 0};
    state->val14 = state->val10;
    state->val1C = state->val18;
}
