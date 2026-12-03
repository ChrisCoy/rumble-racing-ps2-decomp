/* @orig func_00144FA0 0x00144FA0 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern u32 phys_body_create_box(void *params); /* func_00149710 */

/*
 * Structure prepared on stack at sp + 0x20 and passed to func_00149710.
 * Total size: 0x34 bytes (from 0x20 to 0x54).
 */
struct StackParams {
    f32 unk_00;       /* 0x20($sp): param2->unk_20 / 2.0115292f */
    f32 unk_04;       /* 0x24($sp): 15.769588f (0x417c503c) */
    f32 unk_08;       /* 0x28($sp): 2.0115292f (0x4000bce5) */
    f32 unk_0c;       /* 0x2c($sp): 1040.0f (0x44820000) or 10.0f (0x41200000) */
    f32 unk_10;       /* 0x30($sp): param2->unk_24 */
    u32 unk_14;       /* 0x34($sp): 0 */
    u8  pad_18[8];    /* 0x38..0x3F */
    u32 unk_20;       /* 0x40($sp): 0 */
    f32 unk_24;       /* 0x44($sp): param2->unk_30 */
    f32 unk_28;       /* 0x48($sp): param2->unk_2c */
    f32 unk_2c;       /* 0x4c($sp): 1.0f (0x3f800000) */
    u32 unk_30;       /* 0x50($sp): param3 */
};

struct ObjA {
    u8 pad_00[0x0C];
    u32 result;       /* 0x0C */
    u8 pad_10[0x64];
    s32 flag;         /* 0x74 */
};

struct ObjB {
    u8 pad_00[0x20];
    f32 val_20;       /* 0x20 */
    f32 val_24;       /* 0x24 */
    u8 pad_28[0x04];
    f32 val_2c;       /* 0x2C */
    f32 val_30;       /* 0x30 */
};

/*
 * func_00144FA0
 *
 * Prepares a parameter block on the stack using properties from objA and objB,
 * calls func_00149710, and saves the returned value into objA->result.
 */
void car_init_phys_body(struct ObjA *objA, struct ObjB *objB, u32 param3)
{
    struct StackParams sp __attribute__((aligned(16)));

    sp.unk_14 = 0;
    if (objA->flag == 1) {
        sp.unk_0c = 1040.0f;
    } else {
        sp.unk_0c = 10.0f;
    }

    sp.unk_00 = objB->val_20 / 2.0115292f;
    sp.unk_04 = 15.769588f;
    sp.unk_08 = 2.0115292f;
    sp.unk_20 = 0;
    sp.unk_24 = objB->val_30;
    sp.unk_28 = objB->val_2c;
    sp.unk_2c = 1.0f;
    sp.unk_10 = objB->val_24;
    sp.unk_30 = param3;

    objA->result = phys_body_create_box(&sp);
}
