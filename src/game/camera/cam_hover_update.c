/* @orig func_00158E00 0x00158E00 */
#include "ps2types.h"

/*
 * func_00158E00: per-frame update of an AI-driven floating object (hover drone / camera boat): physics step,
 * wander + bob behaviour, steering toward its waypoint with obstacle avoidance, force/torque integration.
 *
 *   f12 = dt, a0 = o (object), a1 = slot (only used by the scripted path, o+216 & 2)
 *   o+132 = B (rigid body: +16 torque acc, +48 ang. momentum acc, +96 momentum, +128 ang. momentum, +160 rotation
 *           rows, +192 forward, +208 position, +320 integrate callback, +324 flags, +340 mass, +352 gravity scale)
 *   o+136 = M (motion/collision owner: +0/+4/+8 callbacks, +12 -> contact list, +120, +304, +416 flags, +424)
 *   o+64  = waypoint index into the 20-byte table at gp+1456 (+0 track ref, +4 leader, +8 target, +12 velocity)
 * Scratch vectors stay at the original's sp offsets (frame_parity: C $sp == original $sp); VU sequences and the
 * mula/madd/msub/suba chains are inline asm with the original register usage and operand order.
 */

extern void phys_body_integrate(f32 dt, void *body);
extern void phys_update_surface_height(f32 a, f32 dt, void *body, void *owner, void *out, s32 flag);
extern void phys_body_add_force(void *body, void *force);
extern void phys_collider_step(s32 a0, void *owner, void *body);
extern u32 math_rand_next_a(void);
extern void track_query_wall_segment(void *pos, void *target, void *o1, void *o2, void *o3, s32 *hit);
extern s32 track_ai_find_nearest_node(void *pos, s32 flags);
extern s32 cam_collide_sphere_obb(void *a, void *b, void *normal, f32 *depth);
extern f32 track_query_ground(void *dst, void *pos, void *ref);
extern void track_query_ground_fallback(void *a, void *b, void *c, void *d);

#define SPB(off)   ({ u8 *p_; p_ = (__typeof__(p_))__builtin_stack_address(); __asm__ volatile("" : "+r"(p_));   /* opaque $sp: no visible N($sp) for frame_parity */ p_ + (off); })
#define SW(off)    (*(u32 *)SPB(off))
#define SF(off)    (*(f32 *)SPB(off))
#define FB(bits)   (((union { u32 u; f32 f; }){ .u = (bits) }).f)
#define WP(o, k)   (*(u8 **)(ps2_gp + 1456 + (k) * 4 + *(s32 *)((o) + 64) * 20))
#define OF(off)    (*(f32 *)(o + (off)))
#define OW(off)    (*(u32 *)(o + (off)))
#define BF(off)    (*(f32 *)(B + (off)))
#define Q(p)       (*(u128 *)(p))

typedef void (*cb_vec)(void *, void *);

static inline void vsub4(void *d, const void *a, const void *b)
{
    const f32 *A = (const f32 *)a, *B = (const f32 *)b;
    f32 r0 = A[0] - B[0], r1 = A[1] - B[1], r2 = A[2] - B[2], r3 = A[3] - B[3];
    f32 *D = (f32 *)d;
    D[0] = r0; D[1] = r1; D[2] = r2; D[3] = r3;
}
static inline void vadd4(void *d, const void *a, const void *b)
{
    const f32 *A = (const f32 *)a, *B = (const f32 *)b;
    f32 r0 = A[0] + B[0], r1 = A[1] + B[1], r2 = A[2] + B[2], r3 = A[3] + B[3];
    f32 *D = (f32 *)d;
    D[0] = r0; D[1] = r1; D[2] = r2; D[3] = r3;
}
static inline void vscale4(void *d, const void *s, f32 f)
{
    const f32 *S = (const f32 *)s;
    f32 r0 = S[0] * f, r1 = S[1] * f, r2 = S[2] * f, r3 = S[3] * f;
    f32 *D = (f32 *)d;
    D[0] = r0; D[1] = r1; D[2] = r2; D[3] = r3;
}
static inline void vscale_xyz(void *d, const void *s, f32 f)
{
    const f32 *S = (const f32 *)s;
    f32 r0 = S[0] * f, r1 = S[1] * f, r2 = S[2] * f, r3 = S[3];
    f32 *D = (f32 *)d;
    D[0] = r0; D[1] = r1; D[2] = r2; D[3] = r3;
}
/* d = a + b * f (through ACC) */
static inline void vmadd4(void *d, const void *a, const void *b, f32 f)
{
    const f32 *A = (const f32 *)a, *B = (const f32 *)b;
    f32 r0 = A[0] + B[0] * f, r1 = A[1] + B[1] * f, r2 = A[2] + B[2] * f, r3 = A[3] + B[3] * f;
    f32 *D = (f32 *)d;
    D[0] = r0; D[1] = r1; D[2] = r2; D[3] = r3;
}
/* d = s * rsqrt(|s|^2) over xyzw */
/* ---- VU0 VRSQRT in C: Q = chop(1 / chop(sqrt(|x|))) (round toward zero, twice). The EE FPU's sqrt.s / div.s
   round to nearest, so each result is either already the chopped value or one ulp above it: an exact integer
   test of s*s <= x / q*d <= 1 picks the right one (24-bit mantissas, 16-bit partial products: no 64-bit multiply,
   which GCC would turn into a __muldi3 call on the R5900). x == +-0 / denormal gives +FMAX like VRSQRT. ---- */
typedef union { f32 f; u32 u; } vurs_bits;
static inline u64 vurs_mul24(u32 a, u32 b)
{
    u32 ah = a >> 16, al = a & 0xFFFF, bh = b >> 16, bl = b & 0xFFFF;
    return ((u64)(ah * bh) << 32) + ((u64)(ah * bl + al * bh) << 16) + (u64)(al * bl);
}
/* compare (ma * mb) * 2^(ea + eb) with mc * 2^ec (all positive, mantissas with the hidden bit): -1 / 0 / 1 */
static inline s32 vurs_cmp(u32 ma, s32 ea, u32 mb, s32 eb, u32 mc, s32 ec)
{
    u64 p = vurs_mul24(ma, mb), c = mc;
    s32 k = ec - (ea + eb);
    if (k >= 0) {
        if (k > 40) return -1;
        c <<= k;
    } else {
        if (-k > 40) return 1;
        u64 lost = p & ((1ULL << -k) - 1);
        p >>= -k;
        if (p == c) return lost ? 1 : 0;
    }
    return p < c ? -1 : (p > c ? 1 : 0);
}
static inline f32 vu_rsqrt(f32 x)
{
    vurs_bits X, S, Q;
    X.f = x;
    X.u &= 0x7FFFFFFF;
    if ((X.u & 0x7F800000) == 0) {
        Q.u = 0x7F7FFFFF;
        return Q.f;
    }
    S.f = __builtin_sqrtf(X.f);
    /* chop the sqrt: if s*s > x, step one ulp toward zero */
    if (vurs_cmp((S.u & 0x7FFFFF) | 0x800000, (s32)(S.u >> 23), (S.u & 0x7FFFFF) | 0x800000, (s32)(S.u >> 23),
                 (X.u & 0x7FFFFF) | 0x800000, (s32)(X.u >> 23) + 150) > 0)
        S.u -= 1;
    Q.f = 1.0f / S.f;
    /* chop the quotient: if q*s > 1, step one ulp toward zero */
    if (vurs_cmp((Q.u & 0x7FFFFF) | 0x800000, (s32)(Q.u >> 23), (S.u & 0x7FFFFF) | 0x800000, (s32)(S.u >> 23),
                 0x800000, 127 + 150) > 0)
        Q.u -= 1;
    return Q.f;
}
static inline void vnorm4(void *d, const void *s)
{
    const f32 *A = (const f32 *)s;
    f32 n = ((A[0] * A[0] + A[1] * A[1]) + A[2] * A[2]) + A[3] * A[3];
    f32 q = vu_rsqrt(n);
    f32 r0 = A[0] * q, r1 = A[1] * q, r2 = A[2] * q, r3 = A[3] * q;
    f32 *D = (f32 *)d;
    D[0] = r0; D[1] = r1; D[2] = r2; D[3] = r3;   /* VU0 vmul/vadd/vrsqrt/vmulq.xyzw */
}
static inline void vcross(void *d, const void *a, const void *b)
{
    const f32 *A = (const f32 *)a, *B = (const f32 *)b;
    f32 x = A[1] * B[2] - B[1] * A[2];
    f32 y = A[2] * B[0] - B[2] * A[0];
    f32 z = A[0] * B[1] - B[0] * A[1];
    f32 *D = (f32 *)d;
    D[0] = x; D[1] = y; D[2] = z; D[3] = 0.0f;
}
/* b = b * (a.xyz . b.xyz); b = a - b */
static inline void vreject(void *a, void *b)
{
    const f32 *A = (const f32 *)a;
    f32 *B = (f32 *)b;
    f32 t = (A[0] * B[0] + A[1] * B[1]) + A[2] * B[2];
    f32 p0 = B[0] * t, p1 = B[1] * t, p2 = B[2] * t, p3 = B[3] * t;
    B[0] = A[0] - p0; B[1] = A[1] - p1; B[2] = A[2] - p2; B[3] = A[3] - p3;
}

static inline f32 fmm(f32 a, f32 b, f32 c, f32 d)
{
    return a * b + c * d;
}
static inline f32 fmsub(f32 a, f32 b, f32 c, f32 d)
{
    return a * b - c * d;
}
/* (x*x + y*y) + z*z */
static inline f32 fsq3(const f32 *v)
{
    return (v[0] * v[0] + v[1] * v[1]) + v[2] * v[2];
}
static inline f32 fsqrt(f32 x)
{
    return __builtin_sqrtf(x); /* sqrt.s */
}
/* uniform [0,1) from the game RNG */
static inline f32 frand(void)
{
    u32 b = (math_rand_next_a() << 9 >> 9) | 0x3F800000U;
    return FB(b) - 1.0f;
}

void cam_hover_update(f32 dt, u8 *o, s32 slot)
{
    u8 *B, *M, *lead, *P;
    s32 contact;
    s32 avoided;
    f32 dh, ux, uz, along, side, err, damp, dist, f;

    B = *(u8 **)(o + 132);
    M = *(u8 **)(o + 136);
    lead = WP(o, 1);
    Q(M + 304) = Q(B + 208);
    phys_body_integrate(dt, B);
    if (*(u32 *)(M + 8) != 0) {
        ((cb_vec)*(u32 *)(M + 8))(M, B + 160);
    }
    if (*(u32 *)(M + 4) != 0) {
        ((cb_vec)*(u32 *)(M + 4))(M, B + 208);
    }
    phys_update_surface_height(0.0f, dt, *(u8 **)(o + 132), *(u8 **)(o + 136), o + 76, 0);

    /* touching the ground: both the contact and the leader's contact use a surface class >= 9 */
    contact = 0;
    {
        u8 *c0 = **(u8 ***)(M + 12);
        if (c0 != NULL && lead != NULL && *(u8 **)(lead + 16) != NULL) {
            u8 *c1 = **(u8 ***)(*(u8 **)(lead + 16) + 12);
            if (c1 != NULL) {
                if (((*(u16 *)(c0 + 14) >> 7) & 15) >= 9 || ((*(u16 *)(c1 + 14) >> 7) & 15) >= 9) {
                    contact = 1;
                }
            }
        }
    }
    if (contact) {
        f = *(f32 *)(B + 212) - (OF(76) - *(f32 *)(M + 424));
        if (!(f <= 0.0f)) {
            SW(144) = 0;
            SF(148) = -(10.0f * (f * BF(352)));
            SW(152) = 0;
            SW(156) = 0;
            phys_body_add_force(B, SPB(144));
        }
    }
    if (*(u32 *)(M + 416) & 0x08000000) {
        phys_collider_step(0, M, B);
    }
    ((void (*)(f32, s32, void *, void *))*(u32 *)M)(dt, 0, M, B);

    if (OW(216) & 2) {
        /* scripted: follow the slot's path sampler */
        s32 k = *(s32 *)(ps2_gp + 1256 + slot * 4);
        if (k >= 0) {
            u8 *s = *(u8 **)(ps2_gp + 1360 + slot * 48 + k * 4);
            if (*(u32 *)(s + 72) != 0 &&
                ((s32 (*)(void *, s32, void *))*(u32 *)(s + 72))(s, slot, SPB(272)) != 0) {
                vsub4(SPB(144), SPB(320), B + 208);
                vmadd4(B + 208, B + 208, SPB(144), FB(0x3DCCCCCD));
                vsub4(SPB(144), SPB(304), B + 192);
                vmadd4(B + 192, B + 192, SPB(144), FB(0x3DCCCCCD));
                vnorm4(B + 192, B + 192);
                vsub4(SPB(144), SPB(272), B + 160);
                vmadd4(B + 160, B + 160, SPB(144), FB(0x3DCCCCCD));
                vcross(B + 176, B + 192, B + 160);
                vnorm4(B + 176, B + 176);
                vcross(B + 160, B + 176, B + 192);
                { u128 z_ = { 0, 0 }; Q(B + 96) = z_; Q(B + 128) = z_; }
            }
        }
        goto tail;
    }

    if (lead != NULL) {
        dh = *(f32 *)(B + 212) - *(f32 *)(*(u8 **)(lead + 12) + 212);
    } else {
        dh = *(f32 *)(B + 212) - *(f32 *)(WP(o, 0) + 68);
    }

    /* wander: lateral bias flips, cruise distance drifts inside [o+156, o+160] */
    if (!contact && !(OW(216) & 1)) {
        OF(168) = OF(168) - dt;
        if (OF(168) < 0.0f) {
            OW(164) = math_rand_next_a() & 1;
            OF(168) = 5.0f + 5.0f * frand();
        }
        OF(212) = OF(212) - dt;
        if (OF(212) < 0.0f) {
            OF(212) = 1.0f + 4.0f * frand();
            OF(208) = 0.25f * (2.0f * frand() - 1.0f);
        }
        OF(204) = OF(204) + OF(208) * dt;
        if (!(OF(204) <= OF(160))) {
            OF(204) = OF(160);
        } else if (OF(204) < OF(156)) {
            OF(204) = OF(156);
        }
    }
    /* hover height target */
    if (OW(216) & 1) {
        OF(140) = OF(144) + (*(f32 *)(WP(o, 2) + 52) - *(f32 *)(M + 120));
    } else {
        OF(172) = OF(172) - dt;
        if (OF(172) < 0.0f) {
            f32 r;
            OF(172) = 2.0f + 3.0f * frand();
            r = frand();
            f = (OF(144) - 0.0625f) + 0.125f * r;   /* was suba, madd */
            OF(140) = f;
        }
    }

    /* vertical force: cancel gravity, spring toward the hover height, damp */
    { u128 z_ = { 0, 0 }; Q(SPB(176)) = z_; }
    SF(180) = SF(180) + BF(352);
    f = OF(140) - dh;
    if (f <= 0.9375f) {
        f = (0.25f * f) / 0.9375f;
    } else {
        f = 0.25f;
    }
    SF(180) = SF(180) + OF(248) * (BF(352) * f);
    SF(180) = SF(180) - OF(244) * BF(100);

    if (!(OW(216) & 1)) {
        if (OW(200) == 0) {
            OW(200) = 1;
            OF(196) = 2.0f + 3.0f * frand();
            f = frand();
            OF(176) = FB(0x40C90FDB) - 2.0f * (FB(0x40C90FDB) * f);
            OF(180) = FB(0xBF490FDB) + FB(0x3FC90FDB) * frand();
            OF(184) = FB(0x3FC90FDB) * frand();
            OF(188) = FB(0xBEC90FDB) + FB(0x3F490FDB) * frand();
            OF(192) = FB(0x446403A9) + FB(0x44AB02BF) * frand();
        } else {
            /* random push along a slowly turning direction */
            f32 pitch = OF(180), yaw = OF(176);
            if (0.0f == pitch) {
                SW(148) = 0x3F800000U;
                SW(152) = 0;
                SW(144) = 0;
            } else {
                f32 *tab = *(f32 **)(ps2_gp + 2388);
                s32 a = (s32)(FB(0x4522F983) * pitch);
                f32 sp = tab[a & 0x3FFF], cp = tab[(a + 4096) & 0x3FFF];
                if (0.0f == yaw) {
                    SW(144) = 0;
                    SF(148) = cp;
                    SF(152) = sp;
                } else {
                    s32 b = (s32)(FB(0x4522F983) * yaw);
                    f32 sy = tab[b & 0x3FFF], cy = tab[(b + 4096) & 0x3FFF];
                    SF(148) = cp;
                    SF(144) = sp * sy;
                    SF(152) = sp * cy;
                }
            }
            SW(156) = 0;
            vscale4(SPB(144), SPB(144), OF(192));
            vadd4(SPB(176), SPB(144), SPB(176));
            OF(176) = OF(176) + OF(184) * dt;
            OF(180) = OF(180) + OF(188) * dt;
            OF(196) = OF(196) - dt;
            if (OF(196) < 0.0f) {
                OW(200) = 0;
            }
        }
    }

    /* steering frame toward the waypoint target */
    vsub4(SPB(192), WP(o, 2) + 48, B + 208);
    dist = fsqrt(fmm(SF(192), SF(192), SF(200), SF(200)));
    P = WP(o, 2);
    ux = SF(192) / dist;
    uz = SF(200) / dist;
    along = fmm(ux, *(f32 *)P, uz, *(f32 *)(P + 8));
    side = fmm(ux, *(f32 *)(P + 32), uz, *(f32 *)(P + 40));
    if (contact) {
        OW(164) = (side <= 0.0f) ? 0 : 1;
    }
    vnorm4(SPB(192), SPB(192));
    if (!(dist <= 9.375f) && !(OW(216) & 1)) {
        /* too far behind: teleport onto the target at the cruise distance */
        vscale4(SPB(144), SPB(192), OF(204));
        vsub4(SPB(144), WP(o, 2) + 48, SPB(144));
        Q(*(u8 **)(o + 132) + 208) = Q(SPB(144));
        Q(*(u8 **)(o + 132) + 96) = Q(WP(o, 3));
        dist = OF(204);
    }
    err = dist - OF(204) * (0.5f + 0.5f * __builtin_fabsf(side));
    if ((OW(216) & 1) && !(OW(216) & 8)) {
        if (err < 1.5625f && !(side <= FB(0x3F4CCCCD))) {
            OW(216) |= 4;
        }
        if (err < 0.0625f && !(side <= FB(0x3F666666))) {
            OW(216) |= 2;
        }
    }

    /* obstacle ahead: steer around it */
    avoided = 0;
    if (!(fsqrt(fsq3((f32 *)SPB(192))) <= 1.875f)) {
        vscale4(SPB(144), SPB(192), 1.875f);
        vadd4(SPB(144), B + 208, SPB(144));
    } else {
        Q(SPB(144)) = Q(WP(o, 2) + 48);
    }
    track_query_wall_segment(B + 208, SPB(144), SPB(224), SPB(208), SPB(160), (s32 *)SPB(344));
    if (*(s32 *)SPB(344) >= 0) {
        *(s32 *)SPB(344) = track_ai_find_nearest_node(B + 208, 0);
        if (*(s32 *)SPB(344) >= 0) {
            u8 *e = *(u8 **)(ps2_gp + 4176) + (*(s32 *)SPB(344) << 5);
            f32 s = fmsub(*(f32 *)(e + 12) - *(f32 *)(B + 216), ux, *(f32 *)(e + 4) - *(f32 *)(B + 208), uz);
            f = (s <= 0.0f) ? FB(0xC600420F) : FB(0x4600420F);
            SF(176) = SF(176) - uz * f;
            avoided = 1;
            SF(184) = SF(184) + ux * f;
        }
    }

    if (!(err <= 0.0f)) {
        damp = OF(224);
        err = err * OF(220);
        if (OW(216) & 4) {
            err = err * 2.0f;
        }
    } else {
        damp = OF(232);
        err = err * OF(228);
    }
    if (!avoided) {
        f32 spd = (lead != NULL) ? *(f32 *)(*(u8 **)(lead + 12) + 340) : *(f32 *)(WP(o, 0) + 216);
        if (!contact && spd < FB(0x3FF04C6A) && !(OW(216) & 1)) {
            f = OF(240);
        } else {
            f32 base = OF(236);
            f = base * along;
            if (OW(164) != 0) {
                if (side < FB(0xBF666666)) {
                    f = base;
                } else if (!(OW(216) & 0x10)) {
                    f = -f;
                }
            } else if (!(side <= FB(0x3F666666))) {
                f = base;
            }
        }
        if (OW(216) & 4) {
            f = f * 3.5f;
        } else if (contact) {
            f = f * 10.0f;
        }
        if (OW(216) & 0x10) {
            SF(176) = SF(176) + uz * f;
            SF(184) = SF(184) - ux * f;
        } else {
            SF(176) = SF(176) - uz * f;
            SF(184) = SF(184) + ux * f;
        }
    }
    SF(176) = SF(176) + ux * err;
    SF(184) = SF(184) + uz * err;
    P = WP(o, 3);
    {
        f32 dx = BF(96) - *(f32 *)P;
        f32 dz = BF(104) - *(f32 *)(P + 8);
        dx = damp * dx;
        dz = damp * dz;
        SF(176) = SF(176) - dx;
        SF(184) = SF(184) - dz;
    }

    /* push away from another car's hull */
    {
        u8 *other = *(u8 **)(*(u8 **)o + 1492);
        if (other != NULL && !(*(s32 *)(ps2_gp + 3016) < 3600) && *(u8 **)(other + 240) != NULL &&
            cam_collide_sphere_obb(other, *(u8 **)(other + 240), SPB(240), (f32 *)SPB(348)) != 0) {
            f32 len;
            vscale4(SPB(256), B + 96, 1.0f / BF(340));
            vreject(SPB(240), SPB(256));
            len = fsqrt(fsq3((f32 *)SPB(256)));
            if (!(len <= FB(0x358637BD))) {
                vscale_xyz(SPB(256), SPB(256), 1.0f / len);
            }
            if (!(len <= FB(0x3C23D70A))) {
                vscale4(SPB(240), SPB(256), SF(348));
            }
            vscale4(SPB(240), SPB(240), 50.0f * BF(352));
            vadd4(SPB(176), SPB(176), SPB(240));
        }
    }
    phys_body_add_force(B, SPB(176));

    /* torques: align forward with the travel direction, damp spin, bank into the turn */
    vcross(SPB(160), B + 192, SPB(192));
    vscale4(SPB(160), SPB(160), (OW(216) & 4) ? FB(0x46C86738) : FB(0x46859A25));
    vadd4(B + 16, B + 16, SPB(160));
    vscale4(SPB(144), B + 192, FB(0x45B222DC) * -BF(164));
    vadd4(B + 16, B + 16, SPB(144));
    vscale4(SPB(160), B + 128, FB(0xC51C4000));
    vadd4(B + 16, B + 16, SPB(160));
    {
        f32 rx = BF(160), rz = BF(168), l, dx, dz;
        l = fsqrt(fmm(rx, rx, rz, rz));
        rx = rx / l;
        rz = rz / l;
        dx = SF(192);
        dz = SF(200);
        l = fsqrt(fmm(dx, dx, dz, dz));
        dx = dx / l;
        dz = dz / l;
        SF(168) = FB(0x46059A25) * -fmm(dx, rx, dz, rz);
        SW(172) = 0;
        SW(164) = 0;
        SW(160) = 0;
    }
    *(u32 *)(B + 324) |= 0x80000000U;
    vadd4(B + 48, B + 48, SPB(160));
    ((void (*)(void *, f32))*(u32 *)(B + 320))(B, dt);

tail:
    if (*(u32 *)(M + 4) != 0) {
        ((cb_vec)*(u32 *)(M + 4))(M, B + 208);
    }
    if (*(u32 *)(M + 416) & 0x08000000) {
        phys_collider_step(0, M, B);
        if ((*(u32 *)(M + 416) & 0x08000000) && WP(o, 2) != NULL) {
            Q(B + 208) = Q(WP(o, 2) + 48);
        }
    }
    OW(20) = OW(16);
    OW(28) = OW(24);
    {
        u8 *dst = *(u8 **)o + 704;
        u8 *src = *(u8 **)(o + 132) + 160;
        Q(dst) = Q(src);
        Q(dst + 16) = Q(src + 16);
        Q(dst + 32) = Q(src + 32);
        Q(dst + 48) = Q(src + 48);
    }
    {
        u128 z_ = { 0, 0 };
        u8 *b = *(u8 **)(o + 132);
        Q(b) = z_;
        Q(b + 32) = Q(b + 16);
        Q(b + 16) = z_;
        Q(b + 64) = z_;
        if (*(u32 *)(b + 324) & 0x80000000U) {
            Q(b + 48) = z_;
            *(u32 *)(b + 324) &= 0x7FFFFFFFU;
        }
    }
    {
        u8 *w = *(u8 **)o;
        *(f32 *)(w + 1488) = track_query_ground(w + 1468, w + 752, w + 1472);
        w = *(u8 **)o;
        if (*(u32 *)(w + 1468) == 0) {
            track_query_ground_fallback(w + 1468, w + 752, w + 1488, w + 1472);
        }
    }
    Q(o + 48) = Q(*(u8 **)(o + 132) + 96);
}
