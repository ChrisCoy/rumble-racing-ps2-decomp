#include "ps2types.h"
#include "game/physics.h"

/* Applies linear `force` at lever arm `offset` with scaled torque: torque += (offset x F) * scale. */
void phys_body_add_force_scaled_torque(f32 torque_scale, f32 *body_f, const f32 *force, const f32 *offset)
{
    f32 cx = (offset[1] * force[2] - offset[2] * force[1]) * torque_scale;
    f32 cy = (offset[2] * force[0] - offset[0] * force[2]) * torque_scale;
    f32 cz = (offset[0] * force[1] - offset[1] * force[0]) * torque_scale;
    f32 cw = 0.0f * torque_scale;

    body_f[0] = body_f[0] + force[0];
    body_f[1] = body_f[1] + force[1];
    body_f[2] = body_f[2] + force[2];
    body_f[3] = body_f[3] + force[3];

    body_f[4] = body_f[4] + cx;
    body_f[5] = body_f[5] + cy;
    body_f[6] = body_f[6] + cz;
    body_f[7] = body_f[7] + cw;
}
