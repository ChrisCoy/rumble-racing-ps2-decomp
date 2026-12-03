#include "ps2types.h"
#include "game/physics.h"

extern void phys_body_step_velocity(void *body, f32 dt, f32 rot_energy); /* func_001489D0 */

/*
 * Per-frame dynamics step for a solid-sphere rigid body:
 * wakes sleeping bodies if |force| >= weight, folds local_torque into world
 * torque, integrates angular velocity by inv_inertia * dt, and delegates linear
 * velocity & sleep update to phys_body_step_velocity.
 */
void phys_body_step_sphere(PhysBody *body, f32 dt)
{
    u32 flags = body->flags;
    f32 tmp[4];
    f32 *torque = (f32 *)&body->torque;
    f32 *ang_vel = (f32 *)&body->ang_velocity;
    f32 s, lsq;

    if ((flags & PHYS_FLAG_STATIC) != 0u) {
        return;
    }
    if ((flags & PHYS_FLAG_SLEEPING) != 0u) {
        const f32 *f = (const f32 *)&body->force;
        f32 mag2 = ((f[2] * f[2]) + (f[1] * f[1] + f[0] * f[0])) + f[3] * f[3];
        if (ps2_sqrtf(mag2) < body->weight) {
            return;
        }
        body->flags = flags & ~PHYS_FLAG_SLEEPING;
    }
    if ((body->flags & PHYS_FLAG_LOCAL_TORQUE) != 0u) {
        const f32 *m = (const f32 *)&body->transform;
        const f32 *v = (const f32 *)&body->local_torque;
        f32 vx = v[0], vy = v[1], vz = v[2];
        tmp[0] = (m[0] * vx + m[4] * vy) + m[8] * vz;
        tmp[1] = (m[1] * vx + m[5] * vy) + m[9] * vz;
        tmp[2] = (m[2] * vx + m[6] * vy) + m[10] * vz;
        tmp[3] = v[3];
        torque[0] = tmp[0] + torque[0];
        torque[1] = tmp[1] + torque[1];
        torque[2] = tmp[2] + torque[2];
        torque[3] = tmp[3] + torque[3];
    }
    s = body->inv_inertia_x * dt;
    tmp[0] = torque[0] * s;
    tmp[1] = torque[1] * s;
    tmp[2] = torque[2] * s;
    tmp[3] = torque[3] * s;
    ang_vel[0] = ang_vel[0] + tmp[0];
    ang_vel[1] = ang_vel[1] + tmp[1];
    ang_vel[2] = ang_vel[2] + tmp[2];
    ang_vel[3] = ang_vel[3] + tmp[3];

    lsq = ((tmp[2] * tmp[2]) + (tmp[0] * tmp[0] + tmp[1] * tmp[1])) + tmp[3] * tmp[3];
    phys_body_step_velocity(body, dt, (0.5f * lsq) * body->inertia_x);
}
