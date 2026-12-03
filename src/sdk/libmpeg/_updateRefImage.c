/* @orig func_001061A8 0x001061A8 */
#include "ps2types.h"

// Struct for the sub-objects referenced by pointers (offset 0x28 accessed frequently)
struct SubObj {
    u8 pad_00[0x18];
    u64 data_18;
    u64 data_20;
    s32 state_28;
    s32 val_2c;
    s32 val_30;
    s32 val_34;
    s32 val_38;
    s32 val_3c;
    s32 val_40;
    s32 val_44;
    s32 val_48;
    s32 val_4c;
    s32 val_50;
    s32 val_54;
    s32 val_58;
    s32 val_5c;
    s32 val_60;
};

// Global variables and pointers identified from disassembly (lui 0x1e, -0xXXXX offsets)
// 0x1e0000 - 0x4854 = 0x001db7ac
// 0x1e0000 - 0x4884 = 0x001db77c
// 0x1e0000 - 0x4a1c = 0x001db5e4
// 0x1e0000 - 0x49f8 = 0x001db608
// 0x1e0000 - 0x49ec = 0x001db614
// 0x1e0000 - 0x49e0 = 0x001db620
// 0x1e0000 - 0x47bc = 0x001db844
// 0x1e0000 - 0x47b8 = 0x001db848
// 0x1e0000 - 0x47b4 = 0x001db84c
// 0x1e0000 - 0x47cc = 0x001db834
// 0x1e0000 - 0x47d0 = 0x001db830
// 0x1e0000 - 0x4a00 = 0x001db600
// 0x1e0000 - 0x49fc = 0x001db604
// 0x1e0000 - 0x49f4 = 0x001db60c
// 0x1e0000 - 0x49f0 = 0x001db610
// 0x1e0000 - 0x49e8 = 0x001db618
// 0x1e0000 - 0x49e4 = 0x001db61c
// 0x1e0000 - 0x4838 = 0x001db7c8
// 0x1e0000 - 0x4840 = 0x001db7c0
// 0x1e0000 - 0x48b8 = 0x001db748
// 0x1e0000 - 0x4850 = 0x001db7b0
// 0x1e0000 - 0x4178 = 0x001dbe88
// 0x1e0000 - 0x4170 = 0x001dbe90
// 0x1e0000 - 0x4890 = 0x001db770
// 0x1e0000 - 0x488c = 0x001db774
// 0x1e0000 - 0x4818 = 0x001db7e8
// 0x1e0000 - 0x4808 = 0x001db7f8

extern s32 D_001DB7AC;
extern s32 D_001DB77C;
extern u8 *D_001DB5E4;

extern struct SubObj *D_001DB608;
extern struct SubObj *D_001DB614;
extern struct SubObj *D_001DB620;

extern struct SubObj *D_001DB844;
extern struct SubObj *D_001DB848;
extern struct SubObj *D_001DB84C;

extern s32 D_001DB834;
extern s32 D_001DB830;

extern struct SubObj *D_001DB600;
extern struct SubObj *D_001DB604;
extern struct SubObj *D_001DB60C;
extern struct SubObj *D_001DB610;
extern struct SubObj *D_001DB618;
extern struct SubObj *D_001DB61C;

extern s32 D_001DB7C8;
extern s32 D_001DB7C0;
extern s32 D_001DB748;
extern s32 D_001DB7B0;
extern u64 D_001DBE88;
extern u64 D_001DBE90;
extern s32 D_001DB770;
extern s32 D_001DB774;
extern s32 D_001DB7E8[];
extern s32 D_001DB7F8[];

/*
 * func_001061A8 (_updateRefImage)
 * Updates reference images/buffers based on configuration flags and counters,
 * swaps active buffer pointers if necessary, and populates the target buffer struct.
 */
s32 _updateRefImage(s32 param_1) {
    s32 threshold;
    u8 *ctx;
    s32 result;
    struct SubObj *target;

    threshold = 4;
    if (D_001DB7AC == 3) {
        threshold = 2;
    }

    ctx = *(u8 **)(D_001DB5E4 + 0x40);
    result = 0;

    if (D_001DB77C == 3) {
        D_001DB844 = D_001DB608;
        D_001DB848 = D_001DB614;
        D_001DB84C = D_001DB620;

        if (*(s32 *)(ctx + 0xa0) + *(s32 *)(ctx + 0xa4) >= threshold) {
            *(s32 *)(ctx + 0xe8) = 0;
            D_001DB834 = 0;
            D_001DB830 = 0;
        }

        if (*(s32 *)(ctx + 0xe8) != 0 || D_001DB834 != 0) {
            if (D_001DB830 == 0) {
                D_001DB600->state_28 = 0;
                D_001DB60C->state_28 = 0;
                D_001DB618->state_28 = 0;
            }
        }
        *(s32 *)(ctx + 0xe8) = 0;

        if (D_001DB7AC == 3) {
            D_001DB834 = 0;
            if (D_001DB600->state_28 == 1 || D_001DB830 != 0) {
                result = (D_001DB604->state_28 == 1);
            }
        } else {
            D_001DB834 = 0;
            if ((D_001DB60C->state_28 == 1 && D_001DB618->state_28 == 1) || D_001DB830 != 0) {
                if (D_001DB610->state_28 == 1) {
                    result = (D_001DB61C->state_28 == 1);
                }
            }
        }
    } else {
        if (param_1 == 0) {
            struct SubObj *t0;
            struct SubObj *a3;
            struct SubObj *v1;

            t0 = D_001DB600;
            a3 = D_001DB604;
            D_001DB604 = t0;

            t0 = D_001DB60C;
            v1 = D_001DB610;
            D_001DB610 = t0;

            t0 = D_001DB618;
            D_001DB600 = a3;
            D_001DB60C = v1;
            D_001DB618 = D_001DB61C;
            D_001DB61C = t0;
        }

        D_001DB844 = D_001DB604;
        D_001DB848 = D_001DB610;
        D_001DB84C = D_001DB61C;

        if (D_001DB7AC == 3) {
            if (D_001DB77C != 2) {
                result = 1;
            } else if (D_001DB600->state_28 == 1) {
                result = 1;
            }
        } else {
            struct SubObj *obj = (D_001DB7AC == 1) ? D_001DB610 : D_001DB61C;
            if (D_001DB77C == 2) {
                if (param_1 != 0 && obj->state_28 == 1) {
                    result = 1;
                } else if (D_001DB60C->state_28 == 1 && D_001DB618->state_28 == 1) {
                    result = 1;
                }
            } else {
                result = 1;
            }
        }
    }

    if (D_001DB7AC == 2) {
        target = D_001DB84C;
    } else if (D_001DB7AC < 3) {
        target = (D_001DB7AC == 1) ? D_001DB848 : (struct SubObj *)0;
    } else {
        target = (D_001DB7AC == 3) ? D_001DB844 : (struct SubObj *)0;
    }

    target->val_2c = D_001DB77C;
    target->val_30 = D_001DB7AC;
    target->val_34 = D_001DB748;
    target->val_38 = D_001DB7C8;
    target->val_3c = D_001DB7B0;
    target->val_40 = D_001DB7C0;
    target->state_28 = 0;

    target->val_44 = D_001DB7E8[0];
    target->val_48 = D_001DB7E8[1];
    target->data_18 = D_001DBE88;
    target->val_4c = D_001DB7E8[2];
    target->data_20 = D_001DBE90;

    target->val_50 = D_001DB7F8[0];
    target->val_54 = D_001DB7F8[1];
    target->val_58 = D_001DB7F8[2];

    target->val_60 = D_001DB774;
    target->val_5c = D_001DB770;

    return result;
}
