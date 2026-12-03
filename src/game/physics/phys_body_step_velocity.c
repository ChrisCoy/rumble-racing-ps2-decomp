/* @orig func_001489D0 0x001489D0 */
#include "ps2types.h"

static inline f32 vec4_len_zxyw(const f32 *v) {
    return ps2_sqrtf((v[2] * v[2] + (v[0] * v[0] + v[1] * v[1])) + v[3] * v[3]);
}

static inline f32 vec4_len_zyxw(const f32 *v) {
    return ps2_sqrtf((v[2] * v[2] + (v[1] * v[1] + v[0] * v[0])) + v[3] * v[3]);
}

void phys_body_step_velocity(f32 dt, f32 energy, void *body_arg) {
    (void)energy;
    u8 *s0 = (u8 *)body_arg;
    f32 *force = (f32 *)(s0 + 0x00);
    f32 *vel = (f32 *)(s0 + 0x60);
    f32 *ang = (f32 *)(s0 + 0x80);
    f32 drag;
    f32 inv_mass;
    f32 max_spd;
    f32 ang_spd;
    f32 lin_spd;

    *(u128 *)(s0 + 0x50) = *(u128 *)(s0 + 0x40);
    if (*(u32 *)(s0 + 0x144) & 0x01000000u) {
        f32 *pos = (f32 *)(s0 + 0xd0);
        const f32 *disp = (const f32 *)(s0 + 0x40);
        pos[0] += disp[0]; pos[1] += disp[1]; pos[2] += disp[2]; pos[3] += disp[3];
        *(u128 *)(s0 + 0x40) = (u128){ 0, 0 };
        *(u32 *)(s0 + 0x144) &= 0xfeffffffu;
    }

    {
        const f32 *grav = (const f32 *)(s0 + 0x110);
        force[0] += grav[0]; force[1] += grav[1]; force[2] += grav[2]; force[3] += grav[3];
    }

    drag = *(f32 *)(s0 + 0x170);
    if (drag != 0.0f) {
        f32 nd = -drag;
        force[0] += vel[0] * nd;
        force[1] += vel[1] * nd;
        force[2] += vel[2] * nd;
        force[3] += vel[3] * nd;
    }

    *(f32 *)(s0 + 0x16c) = vec4_len_zyxw(force);
    inv_mass = 1.0f / *(f32 *)(s0 + 0x164);

    vel[0] += (force[0] * dt) * inv_mass;
    vel[1] += (force[1] * dt) * inv_mass;
    vel[2] += (force[2] * dt) * inv_mass;
    vel[3] += (force[3] * dt) * inv_mass;

    {
        const f32 *m = (const f32 *)(s0 + 0xa0);
        f32 *lvel = (f32 *)(s0 + 0x70);
        lvel[0] = m[0] * vel[0] + m[1] * vel[1] + m[2]  * vel[2];
        lvel[1] = m[4] * vel[0] + m[5] * vel[1] + m[6]  * vel[2];
        lvel[2] = m[8] * vel[0] + m[9] * vel[1] + m[10] * vel[2];
        lvel[3] = 0.0f;
    }

    max_spd = *(f32 *)(s0 + 0x15c);
    if (max_spd > 0.0f) {
        f32 spd = vec4_len_zxyw(vel);
        if (spd > max_spd) {
            f32 sc = max_spd / spd;
            vel[0] *= sc; vel[1] *= sc; vel[2] *= sc; vel[3] *= sc;
        }
    }

    ang_spd = vec4_len_zxyw(ang);
    *(f32 *)(s0 + 0x150) = ang_spd;
    {
        union { u32 u; f32 f; } max_ang;
        max_ang.u = 0x40dd2b0bu;
        if (ang_spd > max_ang.f) {
            f32 sc = max_ang.f / ang_spd;
            ang[0] *= sc; ang[1] *= sc; ang[2] *= sc; ang[3] *= sc;
            *(f32 *)(s0 + 0x150) = max_ang.f;
        }
    }

    lin_spd = vec4_len_zxyw(vel);
    *(f32 *)(s0 + 0x154) = lin_spd;
    *(u32 *)(s0 + 0x144) &= 0xebffffffu;
    if (lin_spd > 1.25f) {
        *(u32 *)(s0 + 0x144) |= 0x10000000u;
    } else if (lin_spd > 0.3125f) {
        *(u32 *)(s0 + 0x144) |= 0x04000000u;
    }

    *(u32 *)(s0 + 0x144) &= 0xd7ffffffu;
    {
        union { u32 u; f32 f; } hi, lo;
        hi.u = 0x40c90fdbu;
        lo.u = 0x3f490fdbu;
        if (*(f32 *)(s0 + 0x150) > hi.f) {
            *(u32 *)(s0 + 0x144) |= 0x20000000u;
        } else if (*(f32 *)(s0 + 0x150) > lo.f) {
            *(u32 *)(s0 + 0x144) |= 0x08000000u;
        }
    }
}
