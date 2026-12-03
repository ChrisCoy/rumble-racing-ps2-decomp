/* @orig func_0012F310 0x0012F310 */
#include "ps2types.h"

/*
 * func_0012F310 (0x0012F310)
 *
 * Initializes and scales animation / interpolation parameters for an object.
 * Multiplies vector components at +0x40 and +0x30 by 255.0f (0x437F0000) using VU0/COP2 macro ops,
 * updates flags at +0x4, scales rate at +0x8 by ~2.0115292f (0x4000BCE5),
 * clears state offsets (+0x60, +0x68, +0x6C), and computes 4-channel step deltas:
 * delta = (target - current) / duration (if duration > 0, else 0).
 */

struct TargetObj {
    u32 unk_00;
    u32 flags;        /* 0x04 */
    f32 rate;         /* 0x08 */
    u8  pad_0c[0x24];
    f32 start[4];     /* 0x30 */
    f32 end[4];       /* 0x40 */
    f32 duration[4];  /* 0x50 */
    u32 unk_60;       /* 0x60 */
    f32 scaled_rate;  /* 0x64 */
    u32 unk_68;       /* 0x68 */
    u32 unk_6c;       /* 0x6c */
    f32 step[4];      /* 0x70 */
};

void fx_emitter_init_color_ramp(struct TargetObj *obj) {
    s32 i;

    for (i = 0; i < 4; i++) {
        obj->end[i] *= 255.0f;
    }
    for (i = 0; i < 4; i++) {
        obj->start[i] *= 255.0f;
    }

    obj->flags |= 0x80000000;
    obj->scaled_rate = obj->rate * 2.0115292f;
    obj->unk_60 = 0;
    obj->unk_68 = 0;
    obj->unk_6c = 0;

    if (obj->rate != 0.0f) {
        obj->flags |= 0x40000000;
    }

    for (i = 0; i < 4; i++) {
        if (obj->duration[i] > 0.0f) {
            obj->step[i] = (obj->end[i] - obj->start[i]) / obj->duration[i];
        } else {
            obj->step[i] = 0.0f;
        }
    }
}
