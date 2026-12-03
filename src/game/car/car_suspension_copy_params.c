/* @orig func_00137400 0x00137400 */
#include "ps2types.h"

struct CarSuspensionDesc {
    f32 values[7];
    f32 extra;
};

struct CarSuspensionState {
    u8 pad0[0x14];
    f32 param_14;
    f32 param_18;
    f32 param_1c;
    f32 param_20;
    f32 param_24;
    f32 param_28;
    f32 param_2c;
    u32 state_30;
    u32 state_34;
    u32 state_38;
    u32 state_3c;
    u8 pad40[0x15c - 0x40];
    u32 state_15c;
    u32 state_160;
    u32 state_164;
};

/**
 * Copies suspension float parameters from `src` into `dst` (+0x14..+0x2C) and
 * zeroes the suspension runtime state words (+0x30..+0x3C, +0x15C..+0x164).
 *
 * @orig func_00137400
 */
void car_suspension_copy_params(struct CarSuspensionState *dst, const struct CarSuspensionDesc *src)
{
    dst->param_14 = src->extra;
    dst->param_18 = src->values[0];
    dst->param_1c = src->values[1];
    dst->param_20 = src->values[2];
    dst->param_24 = src->values[3];
    dst->param_28 = src->values[4];
    dst->param_2c = src->values[5];
    dst->state_30 = 0;
    dst->state_34 = 0;
    dst->state_38 = 0;
    dst->state_3c = 0;
    dst->state_15c = 0;
    dst->state_160 = 0;
    dst->state_164 = 0;
}
