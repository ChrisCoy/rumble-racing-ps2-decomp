#include "ps2types.h"
#include "game/physics.h"

/*
 * Applies linear `force` at lever arm `offset` and projects the resulting torque
 * onto the body's local `axis_idx` (0=X, 1=Y, 2=Z) of `transform`, scaled by `scale`.
 */
void phys_body_add_force_axis_torque(f32 scale, f32 *body_f, const f32 *force, const f32 *offset, s32 axis_idx)
{
    f32 cx, cy, cz, dot;
    const f32 *axis;

    body_f[0] = body_f[0] + force[0];
    body_f[1] = body_f[1] + force[1];
    body_f[2] = body_f[2] + force[2];
    body_f[3] = body_f[3] + force[3];

    cx = offset[1] * force[2] - offset[2] * force[1];
    cy = offset[2] * force[0] - offset[0] * force[2];
    cz = offset[0] * force[1] - offset[1] * force[0];

    axis = body_f + (__builtin_offsetof(PhysBody, transform) / 4) + (axis_idx << 2);
    dot = (cx * axis[0] + cy * axis[1]) + cz * axis[2];

    body_f[4] = body_f[4] + (axis[0] * dot) * scale;
    body_f[5] = body_f[5] + (axis[1] * dot) * scale;
    body_f[6] = body_f[6] + (axis[2] * dot) * scale;
    body_f[7] = body_f[7] + (axis[3] * dot) * scale;
}
