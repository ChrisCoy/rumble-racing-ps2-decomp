/* @orig func_0012FE80 0x0012FE80 */
#include "ps2types.h"

/*
 * func_0012FE80:
 * Initializes a camera or physics/view configuration structure.
 *
 * Arguments:
 *   a0: pointer to struct / array
 *   a1: param (stored at offset 0x14)
 *   a2: param (stored at offset 0x70)
 *   a3: param (stored at offset 0x80)
 *   f12: float param (stored at 0x2c, div by 4.0f stored at 0x28)
 *   f13: float param (stored at 0x38)
 *   f14: float param (stored at 0x3c)
 *   f15: float param (stored at 0x40)
 */

struct ConfigData {
    s32 field_00;
    s32 field_04;
    u32 field_08;
    s32 field_0c;
    s32 field_10;
    u32 field_14;
    s32 field_18;
    s32 field_1c;
    s32 field_20;
    s32 field_24;
    f32 field_28;
    f32 field_2c;
    f32 field_30;
    f32 field_34;
    f32 field_38;
    f32 field_3c;
    f32 field_40;
    f32 field_44;
    f32 field_48;
    f32 field_4c;
    f32 field_50;
    u8 pad_54[0x70 - 0x54];
    u32 field_70;
    s32 field_74;
    s32 field_78;
    s32 field_7c;
    u32 field_80;
};

void fx_emitter_desc_init_cone(struct ConfigData *obj, u32 p1, u32 p2, u32 p3, f32 f12, f32 f13, f32 f14, f32 f15) {
    obj->field_00 = 3;
    obj->field_04 = 0;
    obj->field_08 = 0x08080000;
    obj->field_0c = 0x40;
    obj->field_10 = 0;
    obj->field_14 = p1;

    obj->field_28 = f12 / 4.0f;
    obj->field_2c = f12;
    obj->field_30 = 0.0625f;       /* 0x3d800000 */
    obj->field_34 = 0.25f;         /* 0x3e800000 */
    obj->field_38 = f13;
    obj->field_3c = f14;
    obj->field_40 = f15;

    obj->field_18 = 0;
    obj->field_1c = 0;
    obj->field_20 = 0;
    obj->field_24 = 0;

    obj->field_70 = p2;
    obj->field_74 = 0;
    obj->field_78 = 0;
    obj->field_7c = 0;

    obj->field_44 = 3.14159274f;   /* 0x40490fdb: PI */
    obj->field_48 = 1.04719758f;   /* 0x3f860a92: PI / 3 */
    obj->field_4c = 0.44879895f;   /* 0x3ee5c8fa */
    obj->field_50 = 3.125f;        /* 0x40480000 */

    obj->field_80 = p3;
}
