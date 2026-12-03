/* @orig func_00131BA0 0x00131BA0 */
#include "ps2types.h"

/*
 * func_00131BA0:
 * Multiplies vector param_3 by scalar param_1 (passed in $f12) using VU0 COP2 instructions,
 * then checks and integrates the vector elements [3], [2], [1], [0] into obj->pos[i]
 * against targets limit[i], clamping and updating flag bits in obj->flags (offset 0x34).
 *
 * VU0 macro instructions:
 *   lqc2  $vf1, 0($a1)
 *   qmtc2 $a0, $vf2
 *   vmulx.xyzw $vf1, $vf1, $vf2
 *   sqc2  $vf1, 0($sp)
 * Since inline VU0 vector instructions on R5900 are COP2 MMI ops, we express the vector
 * scaling in C via float array multiplication, matching the 4-component vector layout.
 */

struct SimObject {
    u8 pad0[0x20];
    f32 pos[4];     /* 0x20 .. 0x2C */
    u32 pad30;      /* 0x30 */
    u32 flags;      /* 0x34 */
};

/* Move *pos by d toward lim; on reaching/passing it, clamp to lim and set bit. */
static inline void step_axis(f32 *pos, f32 d, f32 lim, u32 *flags, u32 bit)
{
    if (d > 0.0f) {
        f32 sum = *pos + d;
        if (sum < lim) {
            *pos = sum;
        } else {
            *pos = lim;
            *flags |= bit;
        }
    } else if (d < 0.0f) {
        f32 sum = *pos + d;
        if (sum <= lim) {
            *pos = lim;
            *flags |= bit;
        } else {
            *pos = sum;
        }
    }
}

void fx_particle_step_pos_clamp(struct SimObject *obj, const f32 *vel, const f32 *limit, f32 dt)
{
    f32 delta[4];
    u32 flags;
    s32 i;

    /*
     * Note: In original code:
     * $a0 = obj
     * $a1 = vel (passed via VU0 macro, Ghidra mixed up param register order)
     * $a2 = limit
     * $f12 = dt
     */
    flags = obj->flags;

    /* COP2 VU0 vector scale: delta = vel * dt */
    delta[0] = vel[0] * dt;
    delta[1] = vel[1] * dt;
    delta[2] = vel[2] * dt;
    delta[3] = vel[3] * dt;

    /* Component 3: always integrated */
    step_axis(&obj->pos[3], delta[3], limit[3], &flags, 0x08000000);

    /* Then exactly ONE of components 2 / 1 / 0, picked by the first clear "reached" flag. */
    if ((flags & 0x40000000) == 0) {
        step_axis(&obj->pos[2], delta[2], limit[2], &flags, 0x40000000);
    } else if ((flags & 0x20000000) == 0) {
        step_axis(&obj->pos[1], delta[1], limit[1], &flags, 0x20000000);
    } else if ((flags & 0x10000000) == 0) {
        step_axis(&obj->pos[0], delta[0], limit[0], &flags, 0x10000000);
    }

    obj->flags = flags;
}
