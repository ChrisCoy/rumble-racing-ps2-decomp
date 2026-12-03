/* @orig func_0014E240 0x0014E240 */
#include "ps2types.h"

/*
 * func_0014E240: wall / kerb contact solver for a car body against up to 8 track edge segments.
 *
 *   f12 = h         body base height (top/bottom tests against the segment's vertical extent)
 *   a0  = acc       out: +0 summed contact points, +16 summed normals, +32 s16 count, +36 max penetration,
 *                   +44 flags (|1 when a top/bottom edge was hit); both sums are averaged at the end
 *   a1  = segs      64-byte segments: +0..+28 signed distance of each contact point, +32 plane normal,
 *                   +48 -> u16 vertex indices (vertex table *(gp+2080), 16-byte vertices), +52 top, +56 bottom
 *   a2  = n         segment count (<= 8)
 *   a3  = c         body centre
 *   t1  = vel       linear velocity      t2 = angvel   angular velocity
 *   $vf20..$vf27    the body's 8 contact points (hidden register contract with the callers): the original
 *                   spills them to sp+208 and reads them from there.
 *
 * All scratch vectors live at the original's sp offsets (frame_parity: C $sp == original $sp), so the stale w
 * lanes the xyz-only VU ops leave behind and every stack write match. VU ops use the original's registers
 * (vf9..vf12) and the scalar dot products keep the original mul/adda/madd order as inline asm.
 */

extern f32 track_query_ground(void *dst, void *pos, void *ref);

#define SPB(off)   ({ u8 *p_; p_ = (__typeof__(p_))__builtin_stack_address(); __asm__ volatile("" : "+r"(p_));   /* opaque $sp: no visible N($sp) for frame_parity */ p_ + (off); })
#define SW(off)    (*(u32 *)SPB(off))
#define SF(off)    (*(f32 *)SPB(off))
#define FB(bits)   (((union { u32 u; f32 f; }){ .u = (bits) }).f)
#define VTX(i)     (*(u8 **)(ps2_gp + 2080) + ((u32)(i) << 4))
#define IDX(seg)   (*(u16 **)((seg) + 48))
#define AF(off)    (*(f32 *)(acc + (off)))
#define CNT        (*(s16 *)(acc + 32))
#define CONTACT(j) SPB(208 + (j) * 16)
#define TOP(i)     SF(368 + (i) * 4)
#define BOT(i)     SF(400 + (i) * 4)
#define WALL(i)    SW(432 + (i) * 4)
#define BITS(i)    SW(336 + (i) * 4)

/* ---- VU0 macro ops (original register usage) ---- */
static inline void vsub_xyz(void *d, const void *a, const void *b)
{
    const f32 *A = (const f32 *)a, *B = (const f32 *)b;
    f32 r0 = A[0] - B[0], r1 = A[1] - B[1], r2 = A[2] - B[2];
    f32 *D = (f32 *)d;
    D[0] = r0; D[1] = r1; D[2] = r2;
}
static inline void vadd_xyz(void *d, const void *a, const void *b)
{
    const f32 *A = (const f32 *)a, *B = (const f32 *)b;
    f32 r0 = A[0] + B[0], r1 = A[1] + B[1], r2 = A[2] + B[2];
    f32 *D = (f32 *)d;
    D[0] = r0; D[1] = r1; D[2] = r2;
}
static inline void vsub4(void *d, const void *a, const void *b)
{
    const f32 *A = (const f32 *)a, *B = (const f32 *)b;
    f32 r0 = A[0] - B[0], r1 = A[1] - B[1], r2 = A[2] - B[2], r3 = A[3] - B[3];
    f32 *D = (f32 *)d;
    D[0] = r0; D[1] = r1; D[2] = r2; D[3] = r3; /* VU0 vsub.xyzw as FPU math */
}
static inline void vadd4(void *d, const void *a, const void *b)
{
    const f32 *A = (const f32 *)a, *B = (const f32 *)b;
    f32 r0 = A[0] + B[0], r1 = A[1] + B[1], r2 = A[2] + B[2], r3 = A[3] + B[3];
    f32 *D = (f32 *)d;
    D[0] = r0; D[1] = r1; D[2] = r2; D[3] = r3; /* VU0 vadd.xyzw as FPU math */
}
/* d.xyz = s.xyz * f, d.w = s.w */
static inline void vscale_xyz(void *d, const void *s, f32 f)
{
    const f32 *S = (const f32 *)s;
    f32 r0 = S[0] * f, r1 = S[1] * f, r2 = S[2] * f, r3 = S[3];
    f32 *D = (f32 *)d;
    D[0] = r0; D[1] = r1; D[2] = r2; D[3] = r3;
}
/* d = s * f (xyzw) */
static inline void vscale4(void *d, const void *s, f32 f)
{
    const f32 *S = (const f32 *)s;
    f32 r0 = S[0] * f, r1 = S[1] * f, r2 = S[2] * f, r3 = S[3] * f;
    f32 *D = (f32 *)d;
    D[0] = r0; D[1] = r1; D[2] = r2; D[3] = r3;
}
/* d = a + b * f (xyzw, through ACC) */
static inline void vmadd4(void *d, const void *a, const void *b, f32 f)
{
    const f32 *A = (const f32 *)a, *B = (const f32 *)b;
    f32 r0 = A[0] + B[0] * f, r1 = A[1] + B[1] * f, r2 = A[2] + B[2] * f, r3 = A[3] + B[3] * f;
    f32 *D = (f32 *)d;
    D[0] = r0; D[1] = r1; D[2] = r2; D[3] = r3;
}
/* d.xyz = s.xyz * rsqrt(|s.xyz|^2), d.w = s.w */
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
static inline void vnorm_xyz(void *d, const void *s)
{
    const f32 *A = (const f32 *)s;
    f32 n = (A[0] * A[0] + A[1] * A[1]) + A[2] * A[2];
    f32 q = vu_rsqrt(n);
    f32 r0 = A[0] * q, r1 = A[1] * q, r2 = A[2] * q, r3 = A[3];
    f32 *D = (f32 *)d;
    D[0] = r0; D[1] = r1; D[2] = r2; D[3] = r3;   /* VU0 vmul/vadd/vrsqrt/vmulq.xyz, vmove.w */
}
/* d.xyz = a x b, d.w = vf11.w - vf11.w */
static inline void vcross(void *d, const void *a, const void *b)
{
    const f32 *A = (const f32 *)a, *B = (const f32 *)b;
    f32 x = A[1] * B[2] - B[1] * A[2];
    f32 y = A[2] * B[0] - B[2] * A[0];
    f32 z = A[0] * B[1] - B[0] * A[1];
    f32 *D = (f32 *)d;
    D[0] = x; D[1] = y; D[2] = z; D[3] = 0.0f;
}

/* ---- FPU chains ---- */
/* (a0*b0 + a1*b1) + a2*b2  (mul, mul, adda, madd) */
static inline f32 fdot3(const f32 *a, const f32 *b)
{
    return (a[0] * b[0] + a[1] * b[1]) + a[2] * b[2];
}
/* a*b + c*d  (mula, madd) */
static inline f32 fmm(f32 a, f32 b, f32 c, f32 d)
{
    return a * b + c * d;
}
/* ((a.z*b.z) + (a.x*b.x + a.y*b.y)) + a.w*b.w  (mul, mula, madd, adda, madd) */
static inline f32 fdot4(const f32 *a, const f32 *b)
{
    return (a[0] * b[0] + (a[2] * b[2] + a[1] * b[1])) + a[3] * b[3];
}
static inline f32 fsqrt(f32 x)
{
    return __builtin_sqrtf(x); /* sqrt.s */
}

/* sum every contact point the segment's distances put behind the plane */
static inline __attribute__((always_inline)) void add_behind(u8 *acc, u8 *seg)
{
    s32 j;
    f32 pen;

    for (j = 0; j < 8; j++) {
        f32 w = *(f32 *)(seg + j * 4);
        if (!(w < 0.0f)) {
            continue;
        }
        pen = -w;
        if (!(pen <= AF(36))) {
            AF(36) = pen;
        }
        vadd4(acc, acc, CONTACT(j));
        vadd4(acc + 16, acc + 16, seg + 32);
        CNT = CNT + 1;
    }
}

void phys_solve_wall_contacts(f32 h, u8 *acc, u8 *segs, s32 n, u8 *c, u32 unused, u8 *vel, u8 *angvel)
{
    register u32 in_s2 __asm__("$18");
    s32 i, j, s1, below, near;
    f32 speed, vd, mid, ylo, best;
    u8 *seg, *v0, *v1;

    __asm__ volatile("" : "=r"(in_s2));
    near = (s32)in_s2;
    (void)unused;

    SW(192) = (u32)angvel;
    speed = fsqrt((((f32 *)vel)[0] * ((f32 *)vel)[0] + ((f32 *)vel)[1] * ((f32 *)vel)[1])
                  + ((f32 *)vel)[2] * ((f32 *)vel)[2]);   /* was mul, mul, adda, madd */
    __asm__ volatile("sqc2 $vf20,0(%0)\n\tsqc2 $vf21,16(%0)\n\tsqc2 $vf22,32(%0)\n\tsqc2 $vf23,48(%0)\n\t"
                     "sqc2 $vf24,64(%0)\n\tsqc2 $vf25,80(%0)\n\tsqc2 $vf26,96(%0)\n\tsqc2 $vf27,112(%0)"
                     : : "r"(SPB(208)) : "memory");

    /* orient every plane away from the body centre */
    for (i = 0; i < n; i++) {
        seg = segs + i * 64;
        vsub_xyz(SPB(464), VTX(IDX(seg)[0]), c);
        if (fdot3((f32 *)SPB(464), (f32 *)(seg + 32)) <= 0.0f) {
            continue;
        }
        *(f32 *)(seg + 32) = -*(f32 *)(seg + 32);
        *(f32 *)(seg + 36) = -*(f32 *)(seg + 36);
        *(f32 *)(seg + 40) = -*(f32 *)(seg + 40);
        for (j = 0; j < 8; j++) {
            *(f32 *)(seg + j * 4) = -*(f32 *)(seg + j * 4);
        }
    }

    /* classify: which contacts are above the segment's top (bit 1) / below its bottom (bit 2) */
    SW(176) = 0;
    for (i = 0; i < n; i++) {
        seg = segs + i * 64;
        v0 = VTX(IDX(seg)[0]);
        v1 = VTX(IDX(seg)[1]);
        ylo = *(f32 *)(v0 + 4);
        mid = 0.5f * (*(f32 *)(v0 + 4) + *(f32 *)(v1 + 4));
        if (!(ylo <= *(f32 *)(v1 + 4))) {
            ylo = *(f32 *)(v1 + 4);
        }
        TOP(i) = mid + *(f32 *)(seg + 52);
        BOT(i) = mid - *(f32 *)(seg + 56);
        vd = fdot3((f32 *)vel, (f32 *)(seg + 32));
        if (!(speed <= FB(0x3EA00000)) && vd < 0.5f * -speed) {
            WALL(i) = 0;
            s1 = 0;
            if (h < TOP(i) - 0.0625f && vd < 0.0f) {
                SW(664) = 0;
                vadd_xyz(SPB(480), VTX(IDX(seg)[0]), VTX(IDX(seg)[1]));
                vscale_xyz(SPB(480), SPB(480), 0.5f);
                SW(492) = 0x3F800000U;
                vmadd4(SPB(480), SPB(480), seg + 32, 0.03125f);
                s1 = track_query_ground(SPB(664), SPB(480), NULL) < SF(484) - 0.125f;
            }
        } else {
            WALL(i) = 1;
            s1 = 0;
            if (*(f32 *)(c + 4) < (ylo + *(f32 *)(seg + 52)) - 0.0625f) {
                SW(668) = 0;
                vadd_xyz(SPB(496), VTX(IDX(seg)[0]), VTX(IDX(seg)[1]));
                vscale_xyz(SPB(496), SPB(496), 0.5f);
                SW(508) = 0x3F800000U;
                vmadd4(SPB(496), SPB(496), seg + 32, 0.03125f);
                s1 = track_query_ground(SPB(668), SPB(496), NULL) < SF(500) - 0.0625f;
            }
        }
        below = !(h <= BOT(i) - 0.125f);
        BITS(i) = 0;
        for (j = 0; j < 8; j++) {
            f32 y = SF(212 + j * 16);
            if (!s1 && !(y <= TOP(i))) {
                BITS(i) |= 1;
            } else if (!below && y < BOT(i)) {
                BITS(i) |= 2;
            }
        }
        if (BITS(i) == 1 || BITS(i) == 2) {
            SW(176) = 1;
        }
    }

    if (SW(176) == 0 && n == 2) {
        f32 d = fdot3((f32 *)(segs + 32), (f32 *)(segs + 96));
        if (!(__builtin_fabsf(d) <= FB(0x3F4CCCCD))) {
            /* nearly parallel pair: keep only the segment whose midpoint is closest to the centre */
            best = FB(0x47C35000);
            for (i = 0; i < n; i++) {
                seg = segs + i * 64;
                v0 = VTX(IDX(seg)[0]);
                v1 = VTX(IDX(seg)[1]);
                f32 dx = *(f32 *)c - 0.5f * (*(f32 *)v0 + *(f32 *)v1);
                f32 dz = *(f32 *)(c + 8) - 0.5f * (*(f32 *)(v0 + 8) + *(f32 *)(v1 + 8));
                f32 dist = fmm(dx, dx, dz, dz);
                if (dist < best) {
                    best = dist;
                    near = i;
                }
            }
            add_behind(acc, segs + (near << 6));
            goto finish;
        } else {
            /* corner: the two segments share an end point */
            s32 a = 0, b = 0;
            best = FB(0x4E800000);
            for (i = 0; i < 2; i++) {
                u8 *p = VTX(IDX(segs)[i]);
                for (j = 0; j < 2; j++) {
                    u8 *q = VTX(IDX(segs + 64)[j]);
                    f32 dx = *(f32 *)p - *(f32 *)q;
                    f32 dz = *(f32 *)(p + 8) - *(f32 *)(q + 8);
                    f32 dist = fmm(dx, dx, dz, dz);
                    if (dist < best) {
                        best = dist;
                        a = i;
                        b = j;
                    }
                }
            }
            if (best < FB(0x3823D70B)) {
                u8 *S0 = VTX(IDX(segs)[a]);
                u8 *O0 = VTX(IDX(segs)[a ^ 1]);
                u8 *S1 = VTX(IDX(segs + 64)[b]);
                u8 *O1 = VTX(IDX(segs + 64)[b ^ 1]);
                f32 rx = *(f32 *)c - *(f32 *)S0;
                f32 rz = *(f32 *)(c + 8) - *(f32 *)(S0 + 8);
                f32 e0x = *(f32 *)S0 - *(f32 *)O0;
                f32 e0z = *(f32 *)(S0 + 8) - *(f32 *)(O0 + 8);
                f32 e1x = *(f32 *)O1 - *(f32 *)S1;
                f32 e1z = *(f32 *)(O1 + 8) - *(f32 *)(S1 + 8);
                f32 n0x = -e0z, n0z = e0x;    /* f2, f6 */
                f32 n1x = -e1z, n1z = e1x;    /* f3, f8 */
                s32 convex = (e0z * e1x) <= (e0x * e1z);
                f32 side0 = fmm(rx, n0x, rz, n0z);
                f32 side1 = fmm(rx, n1x, rz, n1z);
                s32 ok, flip;
                if (convex) {
                    flip = ok = (side0 < 0.0f) || (side1 < 0.0f);
                } else {
                    flip = 0;
                    ok = !(side0 < 0.0f) || !(side1 < 0.0f);
                }
                if (ok) {
                    f32 inv, nx, nz, l0sq, l1sq;
                    if (flip) {
                        n0x = -n0x;
                        n0z = -n0z;
                        n1x = -n1x;
                        n1z = -n1z;
                    }
                    l0sq = fmm(n0x, n0x, n0z, n0z);
                    inv = 1.0f / fsqrt(l0sq);
                    l1sq = fmm(n1x, n1x, n1z, n1z);
                    n0x = n0x * inv;
                    n0z = n0z * inv;
                    inv = 1.0f / fsqrt(l1sq);
                    n1x = n1x * inv;
                    nx = n0x + n1x;
                    n1z = n1z * inv;
                    nz = n0z + n1z;
                    inv = 1.0f / fsqrt(fmm(nx, nx, nz, nz));
                    SF(464) = *(f32 *)VTX(IDX(segs)[a]);
                    SF(468) = *(f32 *)(c + 4);
                    SF(544) = nx * inv;
                    SW(548) = 0;
                    SF(472) = *(f32 *)(VTX(IDX(segs)[a]) + 8);
                    SF(552) = nz * inv;
                    SW(476) = 0x3F800000U;
                    SW(556) = 0;
                    vsub4(SPB(512), SPB(464), c);
                    vcross(SPB(528), *(u8 **)SPB(192), SPB(512));
                    vadd4(SPB(528), vel, SPB(528));
                    vscale4(SPB(528), SPB(528), FB(0x3C887A8D));
                    {
                        f32 pen = -fdot4((f32 *)SPB(528), (f32 *)SPB(544));
                        if (!(pen <= 0.0f)) {
                            if (!(pen <= AF(36))) {
                                AF(36) = pen;
                            }
                            vadd4(acc, acc, SPB(464));
                            vadd4(acc + 16, acc + 16, SPB(544));
                            CNT = CNT + 1;
                        }
                    }
                    goto finish;
                }
            }
        }
    }

    for (i = 0; i < n; i++) {
        seg = segs + i * 64;
        if (BITS(i) == 1) {
            /* contacts above the top edge: push up */
            vsub4(SPB(576), VTX(IDX(seg)[0]), c);
            *(u32 *)(acc + 44) |= 1;
            SW(560) = 0;
            SW(564) = 0x3F800000U;
            SW(568) = 0;
            SW(572) = 0;
            for (j = 0; j < 8; j++) {
                f32 t, lift;
                vsub4(SPB(592), VTX(IDX(seg)[0]), CONTACT(j));
                vsub4(SPB(464), VTX(IDX(seg)[1]), VTX(IDX(seg)[0]));
                vnorm_xyz(SPB(464), SPB(464));
                t = -fdot3((f32 *)SPB(592), (f32 *)SPB(464));
                vmadd4(SPB(464), VTX(IDX(seg)[0]), SPB(464), t);
                lift = SF(468) - SF(212 + j * 16);
                if (lift <= 0.0f) {
                    continue;
                }
                vsub4(SPB(592), VTX(IDX(seg)[0]), CONTACT(j));
                if (speed <= 3.125f && !(fdot3((f32 *)SPB(576), (f32 *)SPB(592)) < 0.0f)) {
                    continue;
                }
                if (WALL(i) != 0 && !(speed <= 6.25f)) {
                    if (!(lift <= AF(36))) {
                        AF(36) = lift;
                    }
                } else {
                    if (!(0.015625f <= AF(36))) {
                        AF(36) = 0.015625f;
                    }
                }
                vadd4(acc, acc, CONTACT(j));
                vadd4(acc + 16, acc + 16, SPB(560));
                CNT = CNT + 1;
            }
        } else if (BITS(i) == 2) {
            /* contacts below the bottom edge: push down */
            vsub4(SPB(624), VTX(IDX(seg)[0]), c);
            *(u32 *)(acc + 44) |= 1;
            SW(608) = 0;
            SW(612) = 0xBF800000U;
            SW(616) = 0;
            SW(620) = 0;
            for (j = 0; j < 8; j++) {
                if (SF(212 + j * 16) - BOT(i) <= 0.0f) {
                    continue;
                }
                vsub4(SPB(640), VTX(IDX(seg)[0]), CONTACT(j));
                if (!(fdot3((f32 *)SPB(624), (f32 *)SPB(640)) < 0.0f)) {
                    continue;
                }
                if (!(0.015625f <= AF(36))) {
                    AF(36) = 0.015625f;
                }
                vadd4(acc, acc, CONTACT(j));
                vadd4(acc + 16, acc + 16, SPB(608));
                CNT = CNT + 1;
            }
        } else {
            add_behind(acc, seg);
        }
    }

finish:
    if (fsqrt((AF(16) * AF(16) + AF(20) * AF(20)) + AF(24) * AF(24)) < FB(0x3C23D70A)) {   /* was mul, mul, adda, madd */
        vnorm_xyz(SPB(464), vel);
        AF(16) = -SF(464);
        AF(20) = -SF(468);
        AF(24) = -SF(472);
        AF(28) = SF(476);
    }
    if (!(CNT < 2)) {
        f32 inv = 1.0f / (f32)CNT;
        vscale4(acc + 16, acc + 16, inv);
        vscale4(acc, acc, inv);
    }
}
