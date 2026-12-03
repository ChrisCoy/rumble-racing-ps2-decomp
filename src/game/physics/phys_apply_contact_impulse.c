/* @orig func_0014C870 0x0014C870 */
#include "ps2types.h"

static inline f32 dot4_madd(const f32 *a, const f32 *b) {
    f32 p0 = a[0] * b[0] + a[1] * b[1];
    f32 p2 = a[2] * b[2];
    return (p2 + p0) + a[3] * b[3];
}

void phys_apply_contact_impulse(f32 unused_f12, f32 restitution, f32 max_impulse, f32 friction,
                   u8 *a0, u8 *a1, s32 is_local, f32 *a3, f32 *t0, f32 *t1) {
    (void)unused_f12;
    const f32 *nrm = (const f32 *)(a0 + 0x10);
    f32 pen = *(const f32 *)(a0 + 0x24);
    f32 *depen = (f32 *)(a1 + 0x40);
    f32 v_vel[4];
    f32 ndot;

    depen[0] += nrm[0] * pen;
    depen[1] += nrm[1] * pen;
    depen[2] += nrm[2] * pen;
    /* sp[3] = 0.0f before vadd.xyzw: w still passes through the VU add (clamps NaN/Inf patterns) */
    depen[3] = depen[3] + 0.0f;

    *(u32 *)(a1 + 0x144) |= 0x01000000u;

    if (is_local != 0) {
        *(u128 *)a3 = *(const u128 *)a0;
    } else {
        const f32 *p0 = (const f32 *)a0;
        const f32 *p1 = (const f32 *)(a1 + 0x100);
        a3[0] = p0[0] - p1[0];
        a3[1] = p0[1] - p1[1];
        a3[2] = p0[2] - p1[2];
        a3[3] = p0[3] - p1[3];
    }

    t0[0] = dot4_madd(a3, (const f32 *)(a1 + 0xA0));
    t0[1] = dot4_madd(a3, (const f32 *)(a1 + 0xB0));
    t0[2] = dot4_madd(a3, (const f32 *)(a1 + 0xC0));
    t0[3] = 1.0f;

    /* v_vel = linVel + cross(angVel, a3) */
    {
        const f32 *ang = (const f32 *)(a1 + 0x80);
        const f32 *lin = (const f32 *)(a1 + 0x60);
        f32 cx = ang[1] * a3[2] - ang[2] * a3[1];
        f32 cy = ang[2] * a3[0] - ang[0] * a3[2];
        f32 cz = ang[0] * a3[1] - ang[1] * a3[0];
        v_vel[0] = lin[0] + cx;
        v_vel[1] = lin[1] + cy;
        v_vel[2] = lin[2] + cz;
        v_vel[3] = lin[3];
    }

    ndot = (v_vel[0] * nrm[0] + v_vel[1] * nrm[1]) + v_vel[2] * nrm[2];
    if (ndot >= 0.0f) {
        t1[0] = 0.0f;
        t1[1] = 0.0f;
        t1[2] = 0.0f;
        t1[3] = 0.0f;
        return;
    }

    *(f32 *)(a0 + 0x28) = -ndot;

    {
        f32 lsq = a3[0] * a3[0] + a3[1] * a3[1] + a3[2] * a3[2] + a3[3] * a3[3];
        f32 inv = ps2_rsqrt_div_rz(1.0f, lsq);
        f32 na3[4];
        f32 cos_a, mass, imp_mag;
        const f32 dt_inv = 0.016666668f; /* 0x3c888889 */

        na3[0] = a3[0] * inv;
        na3[1] = a3[1] * inv;
        na3[2] = a3[2] * inv;
        na3[3] = a3[3] * inv;

        cos_a = __builtin_fabsf((nrm[0] * na3[0] + nrm[1] * na3[1]) + nrm[2] * na3[2]);
        mass = *(const f32 *)(a1 + 0x164);
        imp_mag = -(ndot * (((cos_a * cos_a) * (0.75f * mass) + (0.25f * mass)) * restitution)) / dt_inv;
        if (imp_mag > max_impulse) {
            imp_mag = max_impulse;
        }

        t1[0] = nrm[0] * imp_mag;
        t1[1] = nrm[1] * imp_mag;
        t1[2] = nrm[2] * imp_mag;
        t1[3] = nrm[3] * imp_mag;

        if (friction > 0.0f) {
            f32 vn[4];
            f32 *tang = (f32 *)(a0 + 0x40);
            f32 tlen;
            f32 fric_dir[4];
            f32 fric_scale, max_fric;

            vn[0] = nrm[0] * ndot;
            vn[1] = nrm[1] * ndot;
            vn[2] = nrm[2] * ndot;
            vn[3] = nrm[3] * ndot;

            *(u32 *)(a0 + 0x2C) |= 4u;

            tang[0] = v_vel[0] - vn[0];
            tang[1] = v_vel[1] - vn[1];
            tang[2] = v_vel[2] - vn[2];
            tang[3] = v_vel[3] - vn[3];

            tlen = ps2_sqrtf(dot4_madd(tang, tang));
            if (tlen > 1.0e-6f) {
                f32 inv_t = 1.0f / tlen;
                fric_dir[0] = tang[0] * inv_t;
                fric_dir[1] = tang[1] * inv_t;
                fric_dir[2] = tang[2] * inv_t;
                fric_dir[3] = tang[3] * inv_t;
            } else {
                fric_dir[0] = vn[0];
                fric_dir[1] = vn[1];
                fric_dir[2] = vn[2];
                fric_dir[3] = vn[3];
            }

            if (tlen < 0.125f) {
                friction = (friction * tlen) / 0.125f;
            }
            fric_scale = -(friction * imp_mag);
            max_fric = -(15.0f * mass);
            if (fric_scale < max_fric) {
                fric_scale = max_fric;
            }

            t1[0] += fric_dir[0] * fric_scale;
            t1[1] += fric_dir[1] * fric_scale;
            t1[2] += fric_dir[2] * fric_scale;
            t1[3] += fric_dir[3] * fric_scale;
        }
        t1[3] = 0.0f;
    }
}
