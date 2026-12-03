/* @orig func_0015C1E0 0x0015C1E0 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern void cam_race_push_override_slot(s32 idx);
extern void cam_race_pop_override_slot(s32 idx);
extern void cam_ctrl_update(f32 dt, void *obj, s32 slot);

/*
 * External data / tables resolved at link time
 * gp+0x5B0 (0x001F1CA0) is a 20-byte (0x14) struct array.
 */
struct Table5B0 {
    u8 *unk00;       /* +0x00 (gp+0x5B0) */
    void *unk04;     /* +0x04 (gp+0x5B4) */
    void *unk08;     /* +0x08 (gp+0x5B8) */
    void *unk0C;     /* +0x0C (gp+0x5BC) */
    u32 unk10;       /* +0x10 (gp+0x5C0) */
};
_Static_assert(sizeof(struct Table5B0) == 0x14, "Table5B0 size");

extern s32 D_001F1BD8[];
extern s32 D_001F22B8;
extern u8 D_001F1C40[];

/*
 * func_0015C1E0
 *
 * Updates vehicle / racer state given an index and a float parameter.
 * Handles state-flag transitions, triggers subroutines if flags match,
 * calls a callback if present, invokes func_0015DF30, and copies vector
 * / transform data to an associated secondary structure if valid.
 */
void cam_race_update_slot(f32 fval, s32 idx) {
    struct Table5B0 *tbl = (struct Table5B0 *)(ps2_gp + 0x5B0);
    u8 *entry;
    u8 *state;
    u32 flags;
    u8 *subObj;
    void *target;
    void (*cb)(void *, s32);

    entry = tbl[idx].unk00;
    if (entry != NULL) {
        u8 mode = *(u8 *)(entry + 0xc6);
        if (mode == 1 || mode == 7) {
            state = *(u8 **)(tbl[idx].unk00 + 0xa8);
            flags = *(u32 *)(state + 0x1c);
            if (!(flags & 0x02000000) || *(u8 *)(state + 0x6b0) != 0) {
                if (D_001F1BD8[idx] != -1 && D_001F22B8 >= 0xe10) {
                    cam_race_pop_override_slot(idx);
                }
            } else if (D_001F1BD8[idx] == -1) {
                if (flags & 0x40000000) {
                    cam_race_push_override_slot(idx);
                } else {
                    *(u32 *)(state + 0x1c) = flags | 0x04000000;
                }
            }
        }
    }

    entry = &D_001F1C40[idx * 0x30];
    if (*(s32 *)(entry + 0x28) > 0) {
        subObj = *(u8 **)(entry + *(s32 *)(entry + 0x2c) * 4);
        target = tbl[*(s32 *)(subObj + 0x40)].unk04;
        if (target != NULL && (*(u32 *)((u8 *)target + 0x1c) & 0x00040000)) {
            cb = *(void (**)(void *, s32))(subObj + 0x24);
            if (cb != NULL) {
                cb(subObj, idx);
            }
        }

        cam_ctrl_update(fval, subObj, idx);

        u8 *inner = *(u8 **)subObj;
        u8 *dest = *(u8 **)(inner + 0x5d4);
        if (dest != NULL) {
            /* 128-bit vector copy at offset 0x40 and 0x50 */
            *(u128 *)(dest + 0x40) = *(u128 *)(inner + 0x2f0);
            inner = *(u8 **)subObj;
            dest = *(u8 **)(inner + 0x5d4);
            *(u128 *)(dest + 0x50) = *(u128 *)(inner + 0x2f0);

            dest = *(u8 **)(*(u8 **)subObj + 0x5d4);
            *(u32 *)(dest + 0xb4) = *(u32 *)(*(u8 **)subObj + 0x5bc);

            dest = *(u8 **)(*(u8 **)subObj + 0x5d4);
            *(u32 *)(dest + 0xf0) = 0;
        }
    }
}
