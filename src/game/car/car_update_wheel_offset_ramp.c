/* @orig func_00142320 0x00142320 */
#include "ps2types.h"

/*
 * func_00142320:
 * Ramps two per-car parameters toward their targets:
 *   +0x9fc: if flag 0x4 is set, rises by dt/16 up to 0.03125, else falls by
 *           dt/16 down to 0; after a change, pushes the new value to the
 *           object at +0x14 via func_0013E3C0 unless the car's table entry is 0x1f.
 *   +0xa00: if flag 0x8 is set, rises by dt up to 1.0, else falls by dt to 0.
 * The clamps follow the original compare order (store, then overwrite if
 * !(val <= max) / (val < 0)).
 */

extern void car_mesh_apply_wheel_offset(void *obj, f32 delta); /* func_0013E3C0 */

/* $gp + 0xa82 = 0x001F2172: table of 8-byte entries */
extern u8 D_001F2172[];

struct CarSub {
    u8 pad0[0x137];
    u8 unk137;
};

struct Car {
    u8 pad0[0x14];
    void *unk14;
    u8 pad18[0x9f4 - 0x18];
    u32 flags;              /* 0x9f4 */
    u8 pad9f8[4];
    f32 unk9fc;             /* 0x9fc */
    f32 unka00;             /* 0xa00 */
    u8 pada04[4];
    struct CarSub *sub;     /* 0xa08 */
};

void car_update_wheel_offset_ramp(struct Car *car, f32 dt)
{
    f32 val;

    if (car->flags & 4) {
        if (car->unk9fc < 0.03125f) {
            val = car->unk9fc + 0.0625f * dt;
            car->unk9fc = val;
            if (!(val <= 0.03125f))
                car->unk9fc = 0.03125f;
            if (D_001F2172[car->sub->unk137 * 8] != 0x1f)
                car_mesh_apply_wheel_offset(car->unk14, car->unk9fc);
        }
    } else {
        if (!(car->unk9fc <= 0.0f)) {
            val = car->unk9fc - 0.0625f * dt;
            car->unk9fc = val;
            if (val < 0.0f)
                car->unk9fc = 0.0f;
            if (D_001F2172[car->sub->unk137 * 8] != 0x1f)
                car_mesh_apply_wheel_offset(car->unk14, car->unk9fc);
        }
    }

    if (car->flags & 8) {
        if (car->unka00 < 1.0f) {
            val = car->unka00 + dt;
            car->unka00 = val;
            if (!(val <= 1.0f))
                car->unka00 = 1.0f;
        }
    } else {
        if (!(car->unka00 <= 0.0f)) {
            val = car->unka00 - dt;
            car->unka00 = val;
            if (val < 0.0f)
                car->unka00 = 0.0f;
        }
    }
}
