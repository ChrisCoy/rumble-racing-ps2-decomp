/* @orig func_00102928 0x00102928 */
#include "ps2types.h"

/*
 * func_00102928 (_getRef0)
 * Address: 0x00102928
 *
 * Computes reference table entries / sub-tile texture coordinate and clipping
 * parameters for rendering tiles. Populates two 0x1c-byte records and updates
 * global reference tracking tables.
 */

struct RefEntry {
    u32 unk00;
    s32 unk04;
    s32 unk08;
    s32 unk0c;
    s32 unk10;
    u32 unk14;
    u32 unk18;
};

extern u8 D_001DBBF8[];
extern u32 D_001DB5E0;
extern u32 D_001DB4D0[];
extern u32 D_001DB4F0[];

void _getRef0(s32 *param_1, s32 param_2, s32 param_3, s32 param_4,
                   s32 param_5, s32 param_6, s32 param_7, s32 param_8,
                   s64 param_9_in, s64 param_10_in, s64 param_11_in)
{
    s32 param_9 = (s32)param_9_in;
    s32 param_10 = (s32)param_10_in;
    s32 param_11 = (s32)param_11_in;
    u8 *base_bbf8 = D_001DBBF8;
    s32 dbe78_idx = *(s32 *)(base_bbf8 + 0x280);
    s32 idx_140 = dbe78_idx * 0x140;
    s32 entry_count = *(s32 *)(base_bbf8 + idx_140 + 0x12c);

    struct RefEntry *ref0 = (struct RefEntry *)(base_bbf8 + idx_140 + entry_count * 0x1c + 0x48);
    struct RefEntry *ref1 = (struct RefEntry *)(base_bbf8 + idx_140 + entry_count * 0x1c + 0xb8);

    s32 t9 = (param_8 >> 1) + param_6;
    s32 a2 = ((param_10 != 0) ? ((param_9 >> 1) << 1) : (param_9 >> 1)) + param_7 + param_4 + param_2;

    s32 t3 = t9 >> 4;
    s32 t6 = a2 >> 4;

    ref0->unk00 = D_001DB5E0 + ((param_3 + param_4) << 5);
    ref0->unk04 = t9 - (t3 << 4);

    s32 a1_step = param_1[4];
    s32 tile_idx0 = a1_step * t3 + t6;

    a2 = a2 - (t6 << 4);

    if (param_9 & 1) {
        if (a2 + (param_5 << param_10) < 0x10) {
            ref0->unk08 = param_5;
            ref0->unk0c = 0;
        } else {
            s32 span0 = (0x10 >> param_10) - (a2 >> param_10) - 1;
            ref0->unk08 = span0;
            ref0->unk0c = param_5 - span0;
        }
    } else {
        if (a2 + (param_5 << param_10) < 0x11) {
            ref0->unk08 = param_5;
            ref0->unk0c = 0;
        } else {
            s32 span0 = (0x10 >> param_10) - (a2 >> param_10);
            ref0->unk08 = span0;
            ref0->unk0c = param_5 - span0;
        }
    }

    ref0->unk10 = 0x10 << param_10;

    /* lw t0,0(base+idx*0x140); a1 = t0 + count*0x600 (block buffer of this entry) */
    u32 block_base = *(u32 *)(base_bbf8 + dbe78_idx * 0x140) + entry_count * 0x600;

    ref0->unk14 = block_base + (a2 << 4);
    ref0->unk18 = block_base + (a2 << 4) + 0x300;

    s32 p8_div2 = (param_8 + ((u32)param_8 >> 31)) >> 1;
    s32 p8_div4 = (param_8 + ((u32)param_8 >> 31)) >> 2;
    s32 p9_div4 = (param_9 + ((u32)param_9 >> 31)) >> 2;
    s32 p9_div2 = (param_9 + ((u32)param_9 >> 31)) >> 1;

    s32 a3_sub = param_4 >> 1;
    s32 t0_sub = param_5 >> 1;

    s32 t9_sub = p8_div4 + (param_6 >> 1);
    s32 a2_sub = ((param_10 != 0) ? (p9_div4 << 1) : p9_div4) + (param_7 >> 1) + a3_sub + param_2;

    s32 t1_sub = t9_sub >> 3;
    s32 t2_sub = a2_sub >> 3;

    ref1->unk00 = D_001DB5E0 + ((param_3 + a3_sub) << 4) + 0x200;
    ref1->unk04 = t9_sub - (t1_sub << 3);

    a2_sub = a2_sub - (t2_sub << 3);

    if (p9_div2 & 1) {
        if (a2_sub + (t0_sub << param_10) < 8) {
            ref1->unk08 = t0_sub;
            ref1->unk0c = 0;
        } else {
            s32 span1 = (8 >> param_10) - (a2_sub >> param_10) - 1;
            ref1->unk08 = span1;
            ref1->unk0c = t0_sub - span1;
        }
    } else {
        if (a2_sub + (t0_sub << param_10) < 9) {
            ref1->unk08 = t0_sub;
            ref1->unk0c = 0;
        } else {
            s32 span1 = (8 >> param_10) - (a2_sub >> param_10);
            ref1->unk08 = span1;
            ref1->unk0c = t0_sub - span1;
        }
    }

    ref1->unk10 = 8 << param_10;

    s32 delta_x = t1_sub - t3;
    s32 delta_y = t2_sub - t6;
    s32 mult_diff = (delta_x * 2 + delta_y) * 0x180;
    u32 base_diff = mult_diff + block_base;

    ref1->unk14 = base_diff + (a2_sub << 3) + 0x100;
    ref1->unk18 = base_diff + (a2_sub << 3) + 0x400;

    u32 lut_idx0 = (param_11 << 2) | ((param_8 & 1) << 1) | (param_9 & 1);
    u32 lut_idx1 = (param_11 << 2) | ((p8_div2 & 1) << 1) | (p9_div2 & 1);

    u32 code0 = D_001DB4D0[lut_idx0];
    u32 code1 = D_001DB4F0[lut_idx1];

    s32 p1_val0 = param_1[0];
    u8 *dst_slot = base_bbf8 + idx_140 + entry_count * 4;

    *(s32 *)(dst_slot + 8) = p1_val0 + tile_idx0 * 0x180;
    *(u32 *)(dst_slot + 0x28) = code0;
    *(s32 *)(dst_slot + 0x18) = p1_val0 + (tile_idx0 + a1_step) * 0x180;
    *(u32 *)(dst_slot + 0x38) = code1;

    *(s32 *)(base_bbf8 + idx_140 + 0x12c) = entry_count + 1;
}
