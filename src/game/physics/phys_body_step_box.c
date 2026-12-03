/* @orig func_001493E0 0x001493E0 */
#include "ps2types.h"

extern void phys_body_step_velocity(f32 dt, f32 energy, void *body); /* func_001489D0 */

/* Integrates angular velocity (and local-space angular velocity at s0+0x90), then calls func_001489D0. */
void phys_body_step_box(f32 dt, void *body_arg) {
    u8 *s0 = (u8 *)body_arg;
    u32 flags = *(u32 *)(s0 + 0x144);
    const f32 *mat;
    const f32 *v10;
    f32 local[4];
    f32 scaled[4];
    f32 delta[4];
    f32 *ang_vel;
    f32 *local_ang;
    f32 energy;

    if (flags & 1u) {
        return;
    }

    if (flags & 0x40000000u) {
        f32 x = *(f32 *)(s0 + 0x00);
        f32 y = *(f32 *)(s0 + 0x04);
        f32 z = *(f32 *)(s0 + 0x08);
        f32 w = *(f32 *)(s0 + 0x0c);
        f32 len = ps2_sqrtf((z * z + (y * y + x * x)) + w * w);
        if (len < *(f32 *)(s0 + 0x160)) {
            return;
        }
        *(u32 *)(s0 + 0x144) = flags & 0xbfffffffu;
    }

    mat = (const f32 *)(s0 + 0xa0);
    v10 = (const f32 *)(s0 + 0x10);

    /* vcallms 0x160: 3x3 transpose multiply M^T * v10 */
    local[0] = mat[0] * v10[0] + mat[1] * v10[1] + mat[2]  * v10[2];
    local[1] = mat[4] * v10[0] + mat[5] * v10[1] + mat[6]  * v10[2];
    local[2] = mat[8] * v10[0] + mat[9] * v10[1] + mat[10] * v10[2];
    local[3] = 0.0f;

    if (*(u32 *)(s0 + 0x144) & 0x80000000u) {
        const f32 *v30 = (const f32 *)(s0 + 0x30);
        local[0] = v30[0] + local[0];
        local[1] = v30[1] + local[1];
        local[2] = v30[2] + local[2];
        local[3] = v30[3] + local[3];
    }

    {
        const f32 *inv_inertia = (const f32 *)(s0 + 0x120);
        scaled[0] = inv_inertia[0] * (local[0] * dt);
        scaled[1] = inv_inertia[1] * (local[1] * dt);
        scaled[2] = inv_inertia[2] * (local[2] * dt);
        scaled[3] = inv_inertia[3] * (local[3] * dt);
    }

    delta[0] = mat[0] * scaled[0] + mat[4] * scaled[1] + mat[8]  * scaled[2];
    delta[1] = mat[1] * scaled[0] + mat[5] * scaled[1] + mat[9]  * scaled[2];
    delta[2] = mat[2] * scaled[0] + mat[6] * scaled[1] + mat[10] * scaled[2];
    delta[3] = scaled[3];

    ang_vel = (f32 *)(s0 + 0x80);
    ang_vel[0] += delta[0];
    ang_vel[1] += delta[1];
    ang_vel[2] += delta[2];
    ang_vel[3] += delta[3];

    /* Transform updated ang_vel back by M^T (left in vf5..vf7 by vcallms 0x160) */
    local_ang = (f32 *)(s0 + 0x90);
    local_ang[0] = mat[0] * ang_vel[0] + mat[1] * ang_vel[1] + mat[2]  * ang_vel[2];
    local_ang[1] = mat[4] * ang_vel[0] + mat[5] * ang_vel[1] + mat[6]  * ang_vel[2];
    local_ang[2] = mat[8] * ang_vel[0] + mat[9] * ang_vel[1] + mat[10] * ang_vel[2];
    local_ang[3] = ang_vel[3];

    delta[0] *= delta[0];
    delta[1] *= delta[1];
    delta[2] *= delta[2];

    energy = 0.5f * ((delta[0] * *(f32 *)(s0 + 0x130) + delta[1] * *(f32 *)(s0 + 0x134)) + delta[2] * *(f32 *)(s0 + 0x138));
    phys_body_step_velocity(dt, energy, s0);
}
