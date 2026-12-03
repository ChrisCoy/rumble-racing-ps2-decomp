/* @orig func_0015DF90 0x0015DF90 */
#include "ps2types.h"

/* Forward declarations & prototypes */
struct Context;

extern void decal_strip_pack_vif(s32 a0, s32 a1, void *a2, s32 a3, void *t0);
extern void decal_strip_link_sector(s32 a0, s32 a1);
extern s32  tex_bank_get(s32 index);
extern s32  fx_tex_get_handle(s32 a0);
extern void decal_strip_build_gs_state(s32 a0, s32 a1, s32 a2);

static inline f32 r5900_sqrtf(f32 x) {
    return sqrtf(x);
}

/*
 * func_0015DF90
 * Updates particle / ribbon / trail points based on state, computing normal
 * and side vectors using COP2/VU0 operations, updating history if changed.
 */
void skidmark_commit_strip_segment(u8 *obj, s32 force_update, s32 flag) {
    u8 bVar;
    s32 count;
    s32 is_changed;

    is_changed = (force_update != 0);
    bVar = *(u8 *)(obj + 0x38);
    if ((bVar != *(s32 *)(obj + 0x61C)) && (*(s32 *)(obj + 0x61C) != -1)) {
        is_changed = 1;
    }

    if (is_changed && (*(s32 *)(obj + 0x98) > 2)) {
        decal_strip_pack_vif(*(s32 *)(obj + 0x94), *(s32 *)(obj + 0x98), obj + 0xA0, 0x1FD8E0, obj + 0x500);
        decal_strip_link_sector(*(s32 *)(obj + 0x94), *(s32 *)(obj + 0x61C));
        {
            s32 r1 = tex_bank_get(0);
            s32 idx = *(s32 *)(obj + 0x620);
            extern s32 *D_001EAB40[]; /* gp-relative array reference */
            s32 r2 = fx_tex_get_handle(*((s32 *)((u8 *)&D_001EAB40 + idx * 8)));
            decal_strip_build_gs_state(*(s32 *)(obj + 0x94), r1, r2);
        }

        count = *(s32 *)(obj + 0x98);
        /* Shift last 2 entries to positions 0 and 1 */
        *(u128 *)(obj + 0xA0) = *(u128 *)(obj + 0xA0 + (count - 2) * 16);
        *(u128 *)(obj + 0xB0) = *(u128 *)(obj + 0xA0 + (count - 1) * 16);

        *(u32 *)(obj + 0x500) = *(u32 *)(obj + 0x500 + (count - 2) * 4);
        *(u32 *)(obj + 0x504) = *(u32 *)(obj + 0x500 + (count - 1) * 4);
        *(s32 *)(obj + 0x98) = 2;
    }

    *(s32 *)(obj + 0x61C) = *(u8 *)(obj + 0x38);

    /* Vector difference and length */
    f32 diff[4];
    f32 p1[4], p2[4];
    p1[0] = *(f32 *)(obj + 0x10);
    p1[1] = *(f32 *)(obj + 0x14);
    p1[2] = *(f32 *)(obj + 0x18);
    p1[3] = *(f32 *)(obj + 0x1C);

    p2[0] = *(f32 *)(obj + 0x50);
    p2[1] = *(f32 *)(obj + 0x54);
    p2[2] = *(f32 *)(obj + 0x58);
    p2[3] = *(f32 *)(obj + 0x5C);

    diff[0] = p1[0] - p2[0];
    diff[1] = p1[1] - p2[1];
    diff[2] = p1[2] - p2[2];
    diff[3] = p1[3] - p2[3];

    f32 dist = r5900_sqrtf(diff[0] * diff[0] + diff[1] * diff[1] + diff[2] * diff[2] + diff[3] * diff[3]);

    if (!(dist <= 0.00000100000005f)) {
        f32 inv_dist = 1.0f / dist;
        diff[0] *= inv_dist;
        diff[1] *= inv_dist;
        diff[2] *= inv_dist;
        diff[3] *= inv_dist;
    }

    *(s32 *)(obj + 0x618) = 0;

    if (flag != 0) {
        s16 val = *(s16 *)(obj + 0x72);
        u8 *sub = *(u8 **)(obj + 0x8C) + (s32)val * 26;  /* 26-byte records */
        if ((*(u8 *)(sub + 4) & 2) == 0 && *(s16 *)sub != -1 && !(dist <= 0.00625f)) {
            s32 cur_count = *(s32 *)(obj + 0x98);
            u8 *ptrs = obj + 0xA0 + cur_count * 16;
            u8 *colors = obj + 0x500 + cur_count * 4;

            f32 up[4];
            up[0] = *(f32 *)(obj + 0x20);
            up[1] = *(f32 *)(obj + 0x24);
            up[2] = *(f32 *)(obj + 0x28);
            up[3] = *(f32 *)(obj + 0x2C);

            /* Cross product / outer product via VU0 opmula/opmsub */
            f32 cross[4];
            cross[0] = up[1] * diff[2] - up[2] * diff[1];
            cross[1] = up[2] * diff[0] - up[0] * diff[2];
            cross[2] = up[0] * diff[1] - up[1] * diff[0];
            cross[3] = 0.0f;

            f32 scale = *(f32 *)(obj + 0x84);
            cross[0] *= scale;
            cross[1] *= scale;
            cross[2] *= scale;
            cross[3] *= scale;

            /* Point 1 */
            *(f32 *)(ptrs + 0x00) = p1[0] + cross[0];
            *(f32 *)(ptrs + 0x04) = p1[1] + cross[1] + 0.00400000019f;
            *(f32 *)(ptrs + 0x08) = p1[2] + cross[2];
            *(f32 *)(ptrs + 0x0C) = p1[3] + cross[3];

            colors[0] = 0x80;
            colors[1] = 0x80;
            colors[2] = 0x81;
            colors[3] = 0;

            /* Point 2 */
            *(f32 *)(ptrs + 0x10) = p1[0] - cross[0];
            *(f32 *)(ptrs + 0x14) = p1[1] - cross[1] + 0.00400000019f;
            *(f32 *)(ptrs + 0x18) = p1[2] - cross[2];
            *(f32 *)(ptrs + 0x1C) = p1[3] - cross[3];

            colors[4] = 0x80;
            colors[5] = 0x80;
            colors[6] = 0x81;
            colors[7] = 0;

            *(s32 *)(obj + 0x618) = 2;
        }
    }

    decal_strip_pack_vif(*(s32 *)(obj + 0x94),
                  *(s32 *)(obj + 0x98) + *(s32 *)(obj + 0x618),
                  obj + 0xA0,
                  0x1FD8E0,
                  obj + 0x500);
}
