/* @orig func_00162450 0x00162450 */
#include "ps2types.h"

/**
 * track_tri_height_normal - compute triangle face normal (e1 x e2) and ground height Y at (p.x, p.z).
 *
 * Emulates VU0 microprogram 0x1A8 (with round-toward-zero VU DIV and saturation).
 * 2 callers (track_query_ground, ...).
 * @orig func_00162450
 */

/* VU0 DIV (Q = num / den) rounds toward zero; COP1 div.s rounds to nearest. Same exact 24x24 -> 48-bit mantissa
 * check as ps2_rsqrt_div_rz: step the RN quotient down one ULP when |q * den| > |num|. A zero denominator gives
 * +-max as on the VU. */
static inline f32 vu_div_rz(f32 num, f32 den) {
    union { f32 f; u32 u; } nv, dv, qv;
    u32 sign, nu, du, en, mn, ed, md, eq, mq;
    s32 sh;
    nv.f = num;
    dv.f = den;
    sign = (nv.u ^ dv.u) & 0x80000000U;
    nu = nv.u & 0x7FFFFFFFU;
    du = dv.u & 0x7FFFFFFFU;
    if ((du & 0x7F800000U) == 0U) {
        qv.u = sign | 0x7F7FFFFFU;
        return qv.f;
    }
    if ((nu & 0x7F800000U) == 0U) {
        qv.u = sign;
        return qv.f;
    }
    nv.u = nu;
    dv.u = du;
    qv.f = nv.f / dv.f;
    if ((qv.u & 0x7F800000U) == 0U) {
        qv.u = sign;
        return qv.f;
    }
    en = (nu >> 23) & 0xFFU;
    mn = 0x800000U | (nu & 0x7FFFFFU);
    ed = (du >> 23) & 0xFFU;
    md = 0x800000U | (du & 0x7FFFFFU);
    eq = (qv.u >> 23) & 0xFFU;
    mq = 0x800000U | (qv.u & 0x7FFFFFU);
    sh = (s32)en + 150 - (s32)eq - (s32)ed;
    if (sh < 0 || ((u64)mq * (u64)md > ((u64)mn << sh))) {
        qv.u -= 1U;
    }
    qv.u |= sign;
    return qv.f;
}

/* VU0 results saturate to +-max instead of overflowing to infinity. */
static inline f32 vu_clamp(f32 x) {
    union { f32 f; u32 u; } v;
    v.f = x;
    if ((v.u & 0x7F800000U) == 0x7F800000U) {
        v.u = (v.u & 0x80000000U) | 0x7F7FFFFFU;
    }
    return v.f;
}

/* VU0 microprogram 0x1A8 (vcallms after lqc2 vf10..vf13 = v0, v1, v2, p):
 *   vf11 -= vf10; vf12 -= vf10; vf13.xz -= vf10        (edges, point offset)
 *   vf14.xyz = vf11 x vf12 (OPMULA/OPMSUB)              (face normal; vf14.w is left as it was)
 *   vf15.x = e2x*dpz - dpx*e2z; vf16.x = dpx*e1z - e1x*dpz
 *   vf17.x = vf15.x*e1y + vf16.x*e2y; Q = 1 / vf14.y (DIV, round toward zero)
 *   vf17.x = v0.y + vf17.x * Q                           (height at (p.x, p.z))
 * The caller stores vf14 (all four lanes) when out_normal != NULL and returns vf17.x. */
f32 track_tri_height_normal(void *param_1, void *param_2, void *param_3, void *param_4, void *param_5) {
    const f32 *v0 = (const f32 *)param_1;
    const f32 *v1 = (const f32 *)param_2;
    const f32 *v2 = (const f32 *)param_3;
    const f32 *p  = (const f32 *)param_4;

    f32 e1x = v1[0] - v0[0];
    f32 e1y = v1[1] - v0[1];
    f32 e1z = v1[2] - v0[2];

    f32 e2x = v2[0] - v0[0];
    f32 e2y = v2[1] - v0[1];
    f32 e2z = v2[2] - v0[2];

    f32 dpx = p[0] - v0[0];
    f32 dpz = p[2] - v0[2];

    f32 nx = e1y * e2z - e2y * e1z;
    f32 ny = e1z * e2x - e2z * e1x;
    f32 nz = e1x * e2y - e2x * e1y;

    f32 u = e2x * dpz - dpx * e2z;
    f32 v = dpx * e1z - e1x * dpz;

    if (param_5 != NULL) {
        f32 *n = (f32 *)param_5;
        u64 hi;
        union { u32 u; f32 f; } w;
        /* vf14.w is never written by the microprogram: store the live lane, exactly as sqc2 vf14 does. */
        __asm__ volatile("qmfc2 %0, $vf14\n\tpcpyud %0, %0, %0" : "=r"(hi));
        w.u = (u32)(hi >> 32);
        n[0] = nx;
        n[1] = ny;
        n[2] = nz;
        n[3] = w.f;
    }

    return vu_clamp(v0[1] + vu_clamp(vu_clamp(u * e1y + v * e2y) * vu_div_rz(1.0f, ny)));
}
