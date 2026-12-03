#include "ps2types.h"
#include "game/physics.h"

/*
 * PD orientation stabilizer: applies torque `(vec_a x vec_b) * gain - ang_vel * (gain / 4)`,
 * flipping `vec_a` if `dot(vec_a, vec_b) < 0`.
 */
void phys_body_add_align_torque(f32 gain, PhysBody *body, const f32 *vec_a, const f32 *vec_b)
{
    f32 a0 = vec_a[0], a1 = vec_a[1], a2 = vec_a[2];
    f32 dot = (a0 * vec_b[0] + a1 * vec_b[1]) + a2 * vec_b[2];
    f32 cx, cy, cz, cw;
    f32 damp;
    const f32 *ang_vel = (const f32 *)&body->ang_velocity;
    f32 *torque = (f32 *)&body->torque;

    if (dot < 0.0f) {
        a0 = -a0;
        a1 = -a1;
        a2 = -a2;
    }

    cx = (a1 * vec_b[2] - a2 * vec_b[1]) * gain;
    cy = (a2 * vec_b[0] - a0 * vec_b[2]) * gain;
    cz = (a0 * vec_b[1] - a1 * vec_b[0]) * gain;
    cw = 0.0f * gain;

    damp = gain / 4.0f;
    torque[0] = torque[0] + (cx - ang_vel[0] * damp);
    torque[1] = torque[1] + (cy - ang_vel[1] * damp);
    torque[2] = torque[2] + (cz - ang_vel[2] * damp);
    torque[3] = torque[3] + (cw - ang_vel[3] * damp);
}
