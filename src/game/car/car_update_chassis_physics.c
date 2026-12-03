/* @orig func_0013A6D0 0x0013A6D0 */
#include "ps2types.h"

/*
 * func_0013A6D0: per-frame car chassis update (suspension, tyre contact and grip, slip forces, yaw assist).
 *
 *   f12 = dt, a0 = o (car). B = o+12 rigid body, o+16 geometry/track ref, o+2568 driver.
 *
 *   1. pre-forces: o+116 == 1 launch push (B+192 * o+400), 0x20 wheelie push, class tag 35 boost wobble
 *   2. wheel steering rotations (00121780) for the 4 wheels, wheel frames into o+1408 (body matrix B+160)
 *   3. per wheel: pick the deeper of the two contact layers (o+704 / o+768 planes), tyre circle contact
 *      (atan 001641D0 + the sin table), contact frame o+2000.. (side, normal, forward), surface id o+688
 *   4. grip from the surface table gp-28880 (12-byte rows), springs / dampers into o+1920, load split
 *      between the wheels (sp+432), wheel point velocities o+1024 and their frame components o+1088
 *   5. slip angles o+1744.., per wheel lateral / longitudinal forces (0013A090 grip curve, 00148700 / 00148510
 *      / 001484C0 body impulses), engine pitch sound, yaw assist into B+16, contact push into B+64 and the
 *      landing dust (00162670 / 00134BB0 / 00131150)
 *   6. o+1760 slip blend, wheel draw positions o+1200.., airborne timer o+2284
 *
 * Every scratch vector lives at the original's sp offset (frame_parity: C $sp == original $sp) so stale lanes and
 * stack writes match. VU ops use the original registers (vf1..vf4, vf9..vf12, VU0 microprogram 0x100) and the
 * scalar dot products keep the original mul/adda/madd order. 0013A090 never writes $v0: the original re-reads its
 * own $v0 (the wheel mask) after the call, so the mask is used directly. $f26 can be read before it is set on a
 * rear-wheel path (o+336 >= 2 with o+1728 <= 0); it starts as the caller's $f26.
 */

extern void phys_body_add_force(void *body, void *force);
extern void phys_body_add_force_scaled_torque(f32 k, void *body, void *force, void *point);
extern void phys_body_add_force_at_offset(void *body, void *force, void *point);
extern void math_euler_to_matrix(f32 rx, f32 ry, f32 rz, void *out);
extern f32 math_atanf(f32 x);
extern u32 car_calc_tire_grip_limits(f32 max_limit, u8 *vehicle, s32 flag, s32 index, u32 mode, u32 unused_arg, f32 *out1,
                         f32 *out2, f32 *out3, f32 *out4);
extern f32 track_query_ground(void *a0, void *a1, void *a2);
extern s32 fx_get_surface_param(u32 idx);
extern void fx_emitter_spawn_particles(u8 *a0, s32 a1, u8 *a2, u32 a3, s32 t0);

/* the original never uses $f27..$f31 */
register f32 rsv_f27 __asm__("$f27");
register f32 rsv_f28 __asm__("$f28");
register f32 rsv_f29 __asm__("$f29");
register f32 rsv_f30 __asm__("$f30");
register f32 rsv_f31 __asm__("$f31");

#define SPB(off)   ({ u8 *p_; p_ = (__typeof__(p_))__builtin_stack_address(); __asm__ volatile("" : "+r"(p_));   /* opaque $sp: no visible N($sp) for frame_parity */ p_ + (off); })
#define SW(off)    (*(u32 *)SPB(off))
#define SF(off)    (*(f32 *)SPB(off))
#define FB(bits)   (((union { u32 u; f32 f; }){ .u = (bits) }).f)
#define K(bits)    ({ f32 k_ = FB(bits); __asm__("" : "+f"(k_)); k_; })
#define OW(off)    (*(u32 *)(o + (off)))
#define OF(off)    (*(f32 *)(o + (off)))
#define BF(off)    (*(f32 *)(B + (off)))
#define Q(p)       (*(u128 *)(p))
#define CLASS      (*(u8 *)(*(u8 **)(o + 2568) + 311))
#define PI_F       FB(0x40490FDB)
#define HPI_F      FB(0x3FC90FDB)

/* ---- VU0 macro ops (original register usage) ---- */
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
static inline void vmul4(void *d, const void *a, const void *b)
{
    const f32 *A = (const f32 *)a, *B = (const f32 *)b;
    f32 r0 = A[0] * B[0], r1 = A[1] * B[1], r2 = A[2] * B[2], r3 = A[3] * B[3];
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
/* d = a + b * f (through ACC) */
static inline void vmadd4(void *d, const void *a, const void *b, f32 f)
{
    const f32 *A = (const f32 *)a, *B = (const f32 *)b;
    f32 r0 = A[0] + B[0] * f, r1 = A[1] + B[1] * f, r2 = A[2] + B[2] * f, r3 = A[3] + B[3] * f;
    f32 *D = (f32 *)d;
    D[0] = r0; D[1] = r1; D[2] = r2; D[3] = r3;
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
/* d = min(hi, max(lo, x)) */
static inline void vclamp(void *d, const void *lo, const void *x, const void *hi)
{
    const f32 *L = (const f32 *)lo, *X = (const f32 *)x, *H = (const f32 *)hi;
    f32 r[4];
    for (int k = 0; k < 4; k++) {
        f32 t = X[k] > L[k] ? X[k] : L[k];
        r[k] = t < H[k] ? t : H[k];
    }
    f32 *D = (f32 *)d;
    D[0] = r[0]; D[1] = r[1]; D[2] = r[2]; D[3] = r[3];
}
/* d = n * dot3(a, n) (xyzw) */
static inline void vproj(void *d, const void *a, const void *n)
{
    const f32 *A = (const f32 *)a, *N = (const f32 *)n;
    f32 t = (A[0] * N[0] + A[1] * N[1]) + A[2] * N[2];
    f32 r0 = N[0] * t, r1 = N[1] * t, r2 = N[2] * t, r3 = N[3] * t;
    f32 *D = (f32 *)d;
    D[0] = r0; D[1] = r1; D[2] = r2; D[3] = r3;
}
/* d = s * rsqrt(dot4(s, s)) */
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
/* 3 vectors: d[k].xyz = M(rows vf1..vf3) * s[k].xyz, d[k].w = s[k].w (VU0 vmulax/vmadday/vmaddz + vmove.w).
   Microprogram 0x100 does not read anything this leaves in VU registers (it loads vf1..vf4 / vf9 itself and
   writes vf5..vf7 / vf10 before reading them); its one stale input is vf8.w, see vu_prog100. */
static inline void mat3_rows(void *d, const void *m, const void *s)
{
    const f32 *M = (const f32 *)m, *S = (const f32 *)s;
    f32 *D = (f32 *)d;
    for (int k = 0; k < 3; k++) {
        f32 x = S[4 * k], y = S[4 * k + 1], z = S[4 * k + 2], w = S[4 * k + 3];
        f32 r0 = (M[0] * x + M[4] * y) + M[8] * z;
        f32 r1 = (M[1] * x + M[5] * y) + M[9] * z;
        f32 r2 = (M[2] * x + M[6] * y) + M[10] * z;
        D[4 * k] = r0; D[4 * k + 1] = r1; D[4 * k + 2] = r2; D[4 * k + 3] = w;
    }
}
/* VU0 microprogram 0x100 (matrix rows m0..m3 in vf1..vf4, v in vf9 -> vf10), disassembled from the game's
   microcode and written out in C. It builds the transpose in vf5..vf8 (some lanes as 0 + x, which turns -0 into
   +0) and accumulates d = ((T8 * v.w + T7 * v.z) + T6 * v.y) + T5 * v.x with MULAw/MADDAz/MADDAy/MADDx. The
   MULAw reads vf8 in the same pair whose lower op (MOVE.w vf8, vf4) writes vf8.w, so lane w of the first product
   uses vf8.w as it was before the call: `w8`. Afterwards vf8 = (0 + m0.w, 0 + m1.w, m2.w, m3.w). */
static inline void vu_prog100(void *d, const void *m, const void *v, f32 w8)
{
    const f32 *M = (const f32 *)m, *V = (const f32 *)v;
    f32 *D = (f32 *)d;
    /* lane l: ((T8[l] * v.w + T7[l] * v.z) + T6[l] * v.y) + T5[l] * v.x, T5 = (m0.x, 0+m1.x, 0+m2.x, m3.x),
       T6 = (m0.y, m1.y, 0+m2.y, 0+m3.y), T7 = (0+m0.z, m1.z, m2.z, 0+m3.z), T8 = (0+m0.w, 0+m1.w, m2.w, w8) */
    f32 r0 = (((0.0f + M[3]) * V[3] + (0.0f + M[2]) * V[2]) + M[1] * V[1]) + M[0] * V[0];
    f32 r1 = (((0.0f + M[7]) * V[3] + M[6] * V[2]) + M[5] * V[1]) + (0.0f + M[4]) * V[0];
    f32 r2 = ((M[11] * V[3] + M[10] * V[2]) + (0.0f + M[9]) * V[1]) + (0.0f + M[8]) * V[0];
    f32 r3 = ((w8 * V[3] + (0.0f + M[14]) * V[2]) + (0.0f + M[13]) * V[1]) + M[12] * V[0];
    D[0] = r0; D[1] = r1; D[2] = r2; D[3] = r3;
}
/* vf8.w as earlier code left it (the first 0x100 call's stale input): C cannot read VU registers */
static inline f32 vu_vf8_w(void)
{
    u64 hi;
    union { u32 u; f32 f; } w;
    __asm__ volatile("qmfc2 %0, $vf8\n\tpcpyud %0, %0, %0" : "=r"(hi));
    w.u = (u32)(hi >> 32);
    return w.f;
}
/* leave vf8 = (x, y, z, w) as microprogram 0x100 does, for the next call's stale vf8.w read. Built in a GPR
   (pextlw / pcpyld) and moved with qmtc2: no stack slot, so the frame keeps its size. */
static inline void vu_set_vf8(f32 x, f32 y, f32 z, f32 w)
{
    union { f32 f; u32 u; } X, Y, Z, W;
    u64 t0, t1;
    X.f = x; Y.f = y; Z.f = z; W.f = w;
    __asm__ volatile("pextlw %0, %3, %2\n\tpextlw %1, %5, %4\n\tpcpyld %0, %1, %0\n\tqmtc2 %0, $vf8"
                     : "=&r"(t0), "=&r"(t1) : "r"(X.u), "r"(Y.u), "r"(Z.u), "r"(W.u));
}

/* ---- FPU chains ---- */
/* (a0*b0 + a1*b1) + a2*b2  (mul, mul, adda, madd) */
static inline f32 fdot3(const void *pa, const void *pb)
{
    const f32 *a = (const f32 *)pa, *b = (const f32 *)pb;
    return (a[0] * b[0] + a[1] * b[1]) + a[2] * b[2];
}
/* a*b + c*d  (mula, madd) */
static inline f32 fmm(f32 a, f32 b, f32 c, f32 d)
{
    return a * b + c * d;
}
/* (z*z + (x*x + y*y)) + w*w  (mul, mula, madd, adda, madd) */
static inline f32 flen4sq(const void *pv)
{
    const f32 *a = (const f32 *)pv;
    return (a[2] * a[2] + (a[0] * a[0] + a[1] * a[1])) + a[3] * a[3];
}
static inline f32 fsqrt(f32 x)
{
    return __builtin_sqrtf(x); /* sqrt.s (no errno call: -ffreestanding / -fno-math-errno semantics on this target) */
}
static inline f32 sin_tab(s32 t)
{
    return (*(f32 **)(ps2_gp + 2388))[t & 0x3FFF];
}
/* |atan2-like angle| folded into [0, pi/2]; 0 for a tiny vector */
static inline f32 slip_angle(f32 x, f32 z)
{
    f32 a;
    if (__builtin_fabsf(x) < 0.125f && __builtin_fabsf(z) < 0.125f) {
        return 0.0f;
    }
    if (0.0f == z) {
        a = (x < 0.0f) ? FB(0xBFC90FDB) : HPI_F;
    } else {
        f32 q = x / z;
        if (z < 0.0f) {
            a = (x < 0.0f) ? math_atanf(q) - PI_F : PI_F + math_atanf(q);
        } else {
            a = math_atanf(q);
        }
    }
    a = __builtin_fabsf(a);
    if (!(a <= HPI_F)) {
        a = __builtin_fabsf(PI_F - a);
    }
    return a;
}

void car_update_chassis_physics(f32 dt, u8 *o)
{
    u8 *B;
    f32 spd, ramp1, ramp2, steer, inv_dt, drag, grip, k26;
    s32 i, ncompressed;

    {
        register f32 f26_in __asm__("$f26");
        __asm__ volatile("" : "=f"(f26_in));
        k26 = f26_in;
    }
    /* ---- part A: 13A6D0..13BF80 ---- */
    B = *(u8 **)(o + 12);
    spd = BF(340);
    *(f32 *)(ps2_gp - 1952) = *(f32 *)(ps2_gp - 1952) + dt;
    SW(208) = OW(20);
    OW(2548) &= 0xFFFF7FFFU;
    SW(224) = 0;
    o[2606] = 0;
    SW(240) = 0;
    if (*(s32 *)(o + 116) == 1) {
        if (!(OW(2548) & 0x800)) {
            *(f32 *)(*(u8 **)(o + 12) + 348) = OF(364);
            vscale4(SPB(784), *(u8 **)(o + 12) + 192, OF(400));
            if (o[1712] == 0) {
                if (OF(400) < 0.0f) {
                    { u128 z_ = { 0, 0 }; Q(SPB(784)) = z_; }
                } else {
                    SW(788) = 0;
                }
            }
            phys_body_add_force(B, SPB(784));
            OW(400) = 0;
        }
    } else if ((OW(2548) & 0x20) && *(f32 *)(*(u8 **)(o + 12) + 120) < FB(0x40704C6A) && !(OF(400) <= 0.0f) &&
               o[1712] != 0) {
        vscale4(SPB(800), *(u8 **)(o + 12) + 192, OF(400));
        phys_body_add_force(B, SPB(800));
        OW(2548) |= 0x8000;
    }

    /* class 35 boost wobble */
    if (*(u8 *)(ps2_gp + 2690 + ((u32)CLASS << 3)) == 35) {
        f32 b = OF(2572), c = OF(2576);
        if (b < FB(0x3F010550) && !(b <= FB(0x3D810550)) && !(c <= FB(0x3F666666)) && !(BF(340) <= FB(0x40704C6A))) {
            f32 k7 = FB(0x411FFFFE) * (c - FB(0x3F666666));
            f32 k2, k3, g;
            if (b < FB(0x3E010550)) {
                k2 = FB(0x417DF982) * (b - FB(0x3D810550));
            } else {
                k2 = FB(0x40295102) * (FB(0x3F010550) - b);
            }
            if (!(BF(340) <= FB(0x4128357D))) {
                k3 = 1.0f;
            } else {
                k3 = FB(0xBE1783E9) * (FB(0x40704C6A) - BF(340));
            }
            g = -2.0f * BF(352);
            g = g * k7;
            g = k2 * g;
            g = k3 * g;
            vscale4(SPB(816), *(u8 **)(o + 16) + 288, g);
            phys_body_add_force(B, SPB(816));
        }
    }

    *(u16 *)SPB(576) = 0;
    SW(580) = 0;
    *SPB(578) = 0;
    SW(588) = 0;
    { u128 z_ = { 0, 0 }; Q(SPB(544)) = z_; Q(SPB(560)) = z_; }
    o[1712] = 0;
    { u128 z_ = { 0, 0 }; Q(o + 2256) = z_; }
    vscale4(SPB(256), o + 1872, dt);
    SW(272) = 0x3F4E37A5U; SW(276) = 0x3F4E37A5U; SW(280) = 0x3F4E37A5U; SW(284) = 0x3F4E37A5U;
    SW(288) = 0xBF4E37A5U; SW(292) = 0xBF4E37A5U; SW(296) = 0xBF4E37A5U; SW(300) = 0xBF4E37A5U;
    vclamp(SPB(256), SPB(288), SPB(256), SPB(272));
    vadd4(o + 1888, SPB(256), o + 1888);

    /* speed ramps */
    ramp1 = 0.0f;
    ramp2 = 0.0f;
    if (!(spd <= 0.0f)) {
        if (!(spd < FB(0x3F403D22))) {
            if (!(spd <= FB(0x41102DD9))) {
                ramp1 = 1.0f;
            } else {
                ramp1 = (spd - FB(0x3F403D22)) / FB(0x41042A07);
            }
        }
        if (!(spd < FB(0x3F403D22))) {
            if (!(spd <= FB(0x41704C6A))) {
                ramp2 = 1.0f;
            } else {
                ramp2 = (spd - FB(0x3F403D22)) / FB(0x41042A07);
            }
        }
    }
    if (*(f32 *)(*(u8 **)(o + 12) + 340) < FB(0x40902DD9) && !(0.0f == OF(400))) {
        u8 *b2 = *(u8 **)(o + 12);
        if (!(*(f32 *)(b2 + 148) <= 0.0f) && !(OF(1704) <= 0.0f)) {
            SW(224) = 1;
        } else if (*(f32 *)(*(u8 **)(o + 12) + 148) < 0.0f && OF(1704) < 0.0f) {
            SW(224) = 1;
        }
    }
    *(f32 *)(ps2_gp - 2000) = 0.5f * (1.0f - ramp2);
    OF(1708) = (OF(1772) + (OF(1768) + (OF(1760) + OF(1764)))) / K(0x40800000);
    steer = OF(76) * (OF(108) / OF(104));
    math_euler_to_matrix(-steer, OF(1892), FB(0x40490FDB), o + 1216);
    math_euler_to_matrix(-steer, OF(1888), 0.0f, o + 1152);
    math_euler_to_matrix(0.0f, OF(1900), FB(0x40490FDB), o + 1344);
    math_euler_to_matrix(0.0f, OF(1896), 0.0f, o + 1280);
    for (i = 0; i < 4; i++) {
        mat3_rows(o + 1408 + i * 64, *(u8 **)(o + 12) + 160, o + 1152 + i * 64);
    }
    { u128 z_ = { 0, 0 }; Q(o + 1728) = z_; Q(o + 1744) = z_; }
    vcross(SPB(656), o + 1408, B + 176);
    vcross(SPB(672), o + 1536, B + 176);
    SW(1036) = 0;
    {
        const f32 *m1 = (const f32 *)(o + 704), *m2 = (const f32 *)(o + 768);
        vu_prog100(SPB(624), m1, B + 176, vu_vf8_w());
        vu_prog100(SPB(640), m2, B + 176, m1[15]);   /* vf8.w = m3.w of the first call's matrix */
        vu_set_vf8(0.0f + m2[3], 0.0f + m2[7], m2[11], m2[15]);
    }

    /* per wheel: pick the best of the two contact layers */
    for (i = 0; i < 4; i++) {
        s32 best, nhit, nlayer, l;
        f32 maxd, sumd;
        if (*(u16 *)(o + 640 + i * 2) != 0) {
            continue;
        }
        best = -1;
        sumd = 0.0f;
        maxd = FB(0xC0C80000);
        nlayer = 0;
        nhit = 0;
        for (l = 0; l < 2; l++) {
            u8 *P = o + 704 + l * 64 + i * 16;
            u8 *axis = SPB(656 + (i >> 1) * 16);
            f32 c = fdot3((f32 *)P, (f32 *)axis), up, s, co, d;
            up = SF(624 + l * 16 + i * 4);
            if (up < FB(0x3E9D2F1B)) {
                continue;
            }
            if (!(__builtin_fabsf(c) <= FB(0x3C23D70A))) {
                f32 a;
                if (0.0f == c) {
                    a = (up < 0.0f) ? FB(0xBFC90FDB) : FB(0x3FC90FDB);
                } else {
                    f32 q = up / c;
                    if (c < 0.0f) {
                        a = (up < 0.0f) ? math_atanf(q) - FB(0x40490FDB) : FB(0x40490FDB) + math_atanf(q);
                    } else {
                        a = math_atanf(q);
                    }
                }
                {
                    s32 t = (s32)(FB(0x4522F983) * (FB(0x40490FDB) + a));
                    s = sin_tab(t);
                    co = sin_tab(t + 4096);
                }
            } else {
                f32 a;
                if (__builtin_fabsf(up) <= FB(0x3C23D70A)) {
                    continue;
                }
                if (0.0f == up) {
                    a = (c < 0.0f) ? FB(0xBFC90FDB) : FB(0x3FC90FDB);
                } else {
                    f32 q = c / up;
                    if (up < 0.0f) {
                        a = (c < 0.0f) ? math_atanf(q) - FB(0x40490FDB) : FB(0x40490FDB) + math_atanf(q);
                    } else {
                        a = math_atanf(q);
                    }
                }
                {
                    s32 t = (s32)(FB(0x4522F983) * (FB(0x40490FDB) + a));
                    co = sin_tab(t);
                    s = sin_tab(t + 4096);
                }
            }
            /* contact point on the tyre circle (s = along axis, co = along up) */
            SPB(1036)[i] = 1;
            {
                f32 rad = OF(432 + i * 4);
                f32 ka = co * rad, ku = s * rad, dist, lim;
                u8 *pt = SPB(832 + l * 16);
                vmadd4(pt, o + 1456 + i * 64, SPB(656 + (i >> 1) * 16), ka);
                vmadd4(pt, pt, B + 176, ku);
                vsub4(SPB(256), o + 832 + l * 64 + i * 16, pt);
                vmadd4(SPB(256), SPB(256), o + 1408 + i * 64, -OF(448 + i * 4));
                dist = fdot3((f32 *)SPB(256), (f32 *)P);
                lim = OF(1904 + i * 4);
                d = dist / up;
                if (!(d <= lim)) {
                    dist = dist - lim * up;
                    d = lim;
                    vscale4(SPB(256), P, dist);
                    if (nhit == 0) {
                        Q(SPB(864)) = Q(SPB(256));
                    } else {
                        vadd4(SPB(864), SPB(256), SPB(864));
                    }
                    nhit++;
                    vadd4(pt, SPB(256), pt);
                } else {
                    if (!(lim - d <= OF(464 + i * 4))) {
                        d = lim - OF(464 + i * 4);
                    }
                    vmadd4(pt, pt, B + 176, d);
                }
            }
            if (!(d <= maxd)) {
                maxd = d;
                best = l;
            }
            sumd = sumd + d;
            nlayer++;
        }
        if (best < 0) {
            SF(304 + i * 4) = OF(464 + i * 4);
            continue;
        }
        if (nhit > 0) {
            f32 len;
            if (nhit == 2) {
                vscale4(SPB(864), SPB(864), 0.5f);
            }
            len = fsqrt(flen4sq((f32 *)SPB(864)));
            if (!(len <= FB(0x358637BD))) {
                vscale4(SPB(864), SPB(864), 1.0f / len);
            }
            vsub4(SPB(720 + i * 16), SPB(832 + best * 16), B + 208);
            if (!(len <= SF(580))) {
                SF(580) = len;
            }
            vadd4(SPB(544), SPB(544), SPB(720 + i * 16));
            vadd4(SPB(560), SPB(560), SPB(864));
            SW(240) |= 1U << i;
            *(s16 *)SPB(576) = *(s16 *)SPB(576) + 1;
        }
        if (nlayer > 0) {
            sumd = sumd / (f32)nlayer;
        }
        SF(304 + i * 4) = OF(1904 + i * 4) - sumd;
        {
            u8 *surf = *(u8 **)(o + 592 + i * 8 + best * 4);
            *(u32 *)(o + 688 + i * 4) = surf ? surf[11] : 0;
            *(u32 *)(o + 624 + i * 4) = *(u32 *)(o + 592 + i * 8 + best * 4);
        }
        Q(o + 2048 + i * 64) = Q(SPB(832 + best * 16));
        Q(o + 2016 + i * 64) = Q(o + 704 + best * 64 + i * 16);
        vproj(SPB(256), SPB(656 + (i >> 1) * 16), o + 2016 + i * 64);
        vsub4(SPB(256), SPB(656 + (i >> 1) * 16), SPB(256));
        vnorm4(o + 2032 + i * 64, SPB(256));
        vcross(o + 2000 + i * 64, o + 2016 + i * 64, o + 2032 + i * 64);
    }

    if (SW(1036) == 0 || (OW(28) & 0x100000)) {
        { u128 z_ = { 0, 0 }; Q(o + 1920) = z_; }
        Q(o + 1904) = Q(o + 464);
        goto part_end;
    }

    /* tyre grip per surface */
    {
        f32 lo, k;
        if (BF(340) < FB(0x40704C6A)) {
            lo = (FB(0x40704C6A) - BF(340)) / FB(0x40F04C6A);
            k = 1.0f;
        } else {
            lo = 0.0f;
            k = FB(0x3E885D1E) * BF(340);
        }
        if (OW(2548) & 0x10000) {
            k = k * 0.5f;
        }
        for (i = 0; i < 4; i++) {
            s32 st = *(s32 *)(o + 688 + i * 4);
            u8 *row = (u8 *)(ps2_gp - 28880) + st * 12;
            f32 g;
            if ((st == 0 || st == 12 || st == 1 || st == 9 || st == 13 || st == 16 || st == 2) && !(OF(400) <= 0.0f)) {
                OW(1792 + i * 4) = 0;
            } else {
                OF(1792 + i * 4) = *(f32 *)row * k;
            }
            OF(1776 + i * 4) = *(f32 *)(row + 8);
            g = *(f32 *)(row + 4);
            if (!(lo <= 0.0f)) {
                g = g + (1.0f - g) * lo;
            }
            if (OW(2548) & 0x10000) {
                g = g + 0.5f * (1.0f - g);
            }
            SF(688 + i * 4) = FB(0x3F8CCCCD) * (g * OF(2272));
            SF(704 + i * 4) = g * OF(2272);
        }
    }
    {
        u32 fl = OW(2548);
        f32 m = 0.0f;
        s32 scaled = 1;
        if (fl & 4) {
            m = 1.5f;
        } else if (fl & 0x10) {
            m = FB(0x3ECCCCCD);
        } else if (fl & 0x2000) {
            m = FB(0x3F99999A);
        } else {
            scaled = 0;
        }
        if (scaled) {
            vscale4(SPB(256), o + 1808, m);
            vmul4(o + 1840, SPB(704), SPB(256));
            vmul4(o + 1856, SPB(688), SPB(256));
        } else {
            vmul4(o + 1840, SPB(704), o + 1808);
            vmul4(o + 1856, SPB(688), o + 1808);
        }
    }

    /* suspension springs */
    vsub4(o + 1920, o + 464, SPB(304));
    vmul4(o + 1920, o + 576, o + 1920);
    vmul4(o + 1920, o + 1920, o + 480);
    vsub4(SPB(320), o + 1904, SPB(304));
    inv_dt = 1.0f / dt;
    vscale4(SPB(320), SPB(320), inv_dt);
    for (i = 0; i < 4; i++) {
        if (SF(320 + i * 4) <= 0.0f) {
            SF(336 + i * 4) = OF(528 + i * 4);
        } else {
            SF(336 + i * 4) = OF(512 + i * 4);
        }
    }
    vmul4(SPB(352), SPB(336), SPB(320));
    SF(256) = -OF(1920);
    SF(260) = -OF(1924);
    SF(264) = -OF(1928);
    SF(268) = -OF(1932);
    vclamp(SPB(352), SPB(256), SPB(352), o + 1920);
    if (!(OW(28) & 0x02000000)) {
        vadd4(o + 1920, o + 1920, SPB(352));
    }
    Q(o + 1904) = Q(SPB(304));
    ncompressed = 0;
    (void)ncompressed;
    for (i = 0; i < 4; i++) {
        if (OF(1904 + i * 4) < OF(464 + i * 4)) {
            o[1712] |= (u8)(1 << i);
            ncompressed++;
        }
    }
    for (i = 0; i < 4; i++) {
        vsub4(SPB(368 + i * 16), o + 2048 + i * 64, *(u8 **)(o + 12) + 256);
    }
    {
        f32 l0 = fsqrt(fmm(OF(1936), OF(1936), OF(1944), OF(1944)));
        f32 l1 = fsqrt(fmm(OF(1952), OF(1952), OF(1960), OF(1960)));
        f32 l2 = fsqrt(fmm(OF(1968), OF(1968), OF(1976), OF(1976)));
        f32 l3 = fsqrt(fmm(OF(1984), OF(1984), OF(1992), OF(1992)));
        f32 wf, wr, sum;
        u8 bits = o[1712];
        if ((bits & 3) && (bits & 0xC)) {
            sum = l0 + l1;
            wf = (l1 * BF(352)) / sum;
            wr = (l0 * BF(352)) / sum;
        } else if (o[1712] & 3) {
            wr = 0.0f;
            wf = BF(352);
        } else if (o[1712] & 0xC) {
            wf = 0.0f;
            wr = BF(352);
        } else {
            wr = 0.0f;
            wf = wr;
        }
        bits = o[1712];
        if ((bits & 5) && (bits & 0xA)) {
            sum = l2 + l3;
            if (!(sum <= 0.03125f)) {
                SF(432) = -(l3 * wf) / sum;
                SF(436) = -(l2 * wf) / sum;
                SF(440) = -(l3 * wr) / sum;
                SF(444) = -(l2 * wr) / sum;
            } else {
                SF(432) = wf / K(0x40000000);
                SF(436) = wf / K(0x40000000);
                SF(440) = wr / K(0x40000000);
                SF(444) = wr / K(0x40000000);
            }
        } else if (o[1712] & 5) {
            SF(432) = -wf;
            SF(440) = -wr;
            SW(436) = 0;
            SW(444) = 0;
        } else if (o[1712] & 0xA) {
            SW(432) = 0;
            SW(440) = 0;
            SF(436) = -wf;
            SF(444) = -wr;
        } else {
            SW(432) = 0;
            SW(440) = 0;
            SW(436) = 0;
            SW(444) = 0;
        }
    }
    for (i = 0; i < 4; i++) {
        f32 w = SF(432 + i * 4);
        f32 t = BF(180) * w;
        SF(448 + i * 16) = -(BF(176) * t);
        SF(452 + i * 16) = w - BF(180) * t;
        SF(456 + i * 16) = -(BF(184) * t);
        SW(460 + i * 16) = 0;
    }
    for (i = 0; i < 4; i++) {
        u8 *v = o + 1024 + i * 16;
        vcross(SPB(880), B + 128, SPB(368 + i * 16));
        vadd4(v, B + 96, SPB(880));
        OF(1088 + i * 16) = fdot3((f32 *)v, (f32 *)(o + 2000 + i * 64));
        OF(1092 + i * 16) = fdot3((f32 *)v, (f32 *)(o + 2016 + i * 64));
        OF(1096 + i * 16) = fdot3((f32 *)v, (f32 *)(o + 2032 + i * 64));
        OW(1100 + i * 16) = 0;
    }

    /* ---- part B: slip angles, tyre forces ---- */
    { u128 z_ = { 0, 0 }; Q(SPB(512)) = z_; Q(SPB(528)) = z_; }
    if (o[1712] != 0) {
        f32 af, ar, t;
        af = slip_angle((OF(1088) + OF(1104)) / K(0x40000000), (OF(1096) + OF(1112)) / K(0x40000000));
        ar = slip_angle((OF(1120) + OF(1136)) / K(0x40000000), (OF(1128) + OF(1144)) / K(0x40000000));
        if (ar < HPI_F) {
            t = ar / HPI_F;
        } else {
            t = 1.0f;
        }
        OF(1756) = t;
        OF(1752) = t;
        if (af < HPI_F) {
            t = af / HPI_F;
        } else {
            t = 1.0f;
        }
        OF(1748) = t;
        OF(1744) = t;
        for (i = 0; i < 4; i++) {
            f32 v = __builtin_fabsf(OF(1088 + i * 16));
            if (v < 0.125f) {
                OW(1744 + i * 4) = 0;
            } else if (v < 3.125f) {
                OF(1744 + i * 4) = OF(1744 + i * 4) * ((v - 0.125f) / 3.0f);
            }
        }
    }
    if (!(0.0f == OF(340)) && *(s32 *)(o + 116) != 1) {
        f32 r = OF(320) / OF(340);
        f32 wa = OF(1128) / OF(440), wb = OF(1144) / OF(444), d;
        wa = FB(0x42700000) * wa;
        wb = FB(0x42700000) * wb;
        wa = wa / FB(0x40C90FDB);
        wb = wb / FB(0x40C90FDB);
        d = __builtin_fabsf(r - wa);
        if (!(d <= 360.0f)) {
            OW(1736) = 0x3F800000U;
        } else if (!(d <= 15.0f)) {
            OF(1736) = (d - 15.0f) / FB(0x43AC8000);
        }
        d = __builtin_fabsf(r - wb);
        if (!(d <= 360.0f)) {
            OW(1740) = 0x3F800000U;
        } else if (!(d <= 15.0f)) {
            OF(1740) = (d - 15.0f) / FB(0x43AC8000);
        }
        d = (wa + wb) / K(0x40000000) - r;
        OF(392) = d;
        OF(396) = __builtin_fabsf(d);
    } else {
        OW(392) = 0;
        OW(396) = 0;
    }
    OW(380) = 0;
    {
        f32 t = BF(356) * BF(120), u = BF(120) * OF(108);
        t = t * u;
        drag = -t / OF(416);
        if (!(OF(1708) <= 0.25f)) {
            drag = 0.0f;
        } else {
            drag = drag * (1.0f - 4.0f * OF(1708));
        }
    }
    {
        u32 fl = OW(2548);
        f32 g;
        if (fl & 4) {
            grip = 2.0f * OF(2276);
        } else if (fl & 0x2000) {
            grip = FB(0x3FA00000) * OF(2276);
        } else {
            grip = OF(2276);
        }
        g = OF(2544);
        if (g < 0.0f) {
            grip = 0.0f;
        } else if (g < 1.0f) {
            grip = grip * g;
        }
    }

    for (i = 0; i < 4; i++) {
        u8 *N = o + 2000 + i * 64;
        u32 mask;
        s32 st;
        f32 sel, tgt, lim2, sl;
        if (!(OF(1904 + i * 4) < OF(464 + i * 4))) {
            continue;
        }
        mask = (1U << i) & 0xFF;
        if (*(s32 *)(o + 688 + i * 4) == 7) {
            o[2604] |= (u8)mask;
        }
        if (*(s32 *)(o + 688 + i * 4) == 18) {
            o[2605] |= (u8)mask;
        }
        SF(896) = -(BF(176) * OF(1920 + i * 4));
        SF(900) = -(BF(180) * OF(1920 + i * 4));
        SF(904) = -(BF(184) * OF(1920 + i * 4));
        SW(908) = 0;
        SF(912) = fdot3(SPB(896), N);
        SF(916) = fdot3(SPB(896), N + 16);
        SF(920) = fdot3(SPB(896), N + 32);
        SW(924) = 0;
        SF(912) = SF(912) + 0.5f * fdot3(N, SPB(448 + i * 16));
        SF(916) = SF(916) + fdot3(N + 16, SPB(448 + i * 16));
        SF(920) = SF(920) + 0.5f * fdot3(N + 32, SPB(448 + i * 16));
        SF(912) = SF(912) + drag;
        car_calc_tire_grip_limits(__builtin_fabsf(SF(916)), o, (s32)SW(224), i, mask, (u32)(o + 1088 + i * 16),
                      (f32 *)SPB(1040), (f32 *)SPB(1044), (f32 *)SPB(1048), (f32 *)SPB(1052));
        lim2 = SF(1048) + (SF(1048) - SF(1052));
        if (mask & 3) {
            tgt = 0.0f;
            sel = OF(404);
        } else {
            sel = OF(408);
            tgt = 0.0f;
            if (0.0f == sel) {
                tgt = OF(400);
            }
            if (!(0.0f == OF(340)) && *(s32 *)(o + 116) != 1) {
                k26 = (OF(392) * *(f32 *)(*(u8 **)(o + 124) + 20)) / dt;
                tgt = tgt - k26 / OF(432 + i * 4);
            }
        }

        /* lateral force */
        if (!(0.0f == sel)) {
            f32 sx = OF(1096 + i * 16), v;
            if (!(sx <= FB(0x3EA00000)) || sx < FB(0xBEA00000)) {
                s32 neg = !(sx <= FB(0x3EA00000));
                f32 asx = neg ? sx : -sx;
                if (!(asx <= 6.25f)) {
                    OW(1728 + i * 4) = 0x3F800000U;
                    v = SF(1044);
                } else {
                    OF(1728 + i * 4) = (asx - FB(0x3EA00000)) / FB(0x40BE0000);
                    if (i == 2 || i == 3) {
                        v = 4.0f * SF(1040) - OF(1728 + i * 4) * (SF(1040) - SF(1044));
                    } else {
                        v = SF(1040) - OF(1728 + i * 4) * (SF(1040) - SF(1044));
                    }
                }
                if (!(v <= sel)) {
                    v = sel;
                }
                SF(920) = neg ? -v : v;
            } else {
                OW(1728 + i * 4) = 0;
                v = SF(920);
                if (v <= 0.0f) {
                    v = -v;
                    if (!(v <= sel)) {
                        v = sel;
                    }
                    if (!(v <= SF(1040))) {
                        OW(1728 + i * 4) = 0x3DCCCCCDU;
                        v = SF(1040);
                    } else {
                        o[2606] |= (u8)mask;
                    }
                    SF(920) = -v;
                } else {
                    if (!(v <= sel)) {
                        v = sel;
                    }
                    if (!(v <= SF(1040))) {
                        OW(1728 + i * 4) = 0x3DCCCCCDU;
                        v = SF(1040);
                    } else {
                        o[2606] |= (u8)mask;
                    }
                    SF(920) = v;
                }
            }
        } else if (!(0.0f == tgt)) {
            f32 w = OF(1728 + i * 4);
            if (!(w <= 0.0f)) {
                f32 v = SF(1040) + w * (SF(1044) - SF(1040));
                SF(920) = !(tgt <= 0.0f) ? v : -v;
            } else if (!(tgt <= SF(1040))) {
                OW(1728 + i * 4) = 0x3DCCCCCDU;
                SF(920) = SF(1040);
            } else if (tgt < -SF(1040)) {
                OW(1728 + i * 4) = 0x3DCCCCCDU;
                SF(920) = -SF(1040);
            } else {
                SF(920) = tgt;
            }
        }
        if (!(OF(1096 + i * 16) <= 0.0f)) {
            SF(920) = SF(920) - OF(1792 + i * 4);
        } else {
            SF(920) = SF(920) + OF(1792 + i * 4);
        }
        if ((mask & 0xC) && *(s8 *)(o + 336) >= 2) {
            if (!(OF(1728 + i * 4) <= 0.0f)) {
                f32 m = OF(392);
                if (m < 0.0f) {
                    k26 = -SF(1040) * OF(432 + i * 4);
                } else {
                    k26 = 0.0f;
                    if (!(m <= 0.0f)) {
                        k26 = SF(1040) * OF(432 + i * 4);
                    }
                }
            }
            OF(380) = OF(380) + k26 / OF(340);
        }
        if (!(sel <= FB(0x3F4CCCCD) * OF(72))) {
            OW(1872 + i * 4) = 0;
        } else {
            f32 g = OF(340);
            if (0.0f == g || (mask & 3) ||
                *(u8 *)(ps2_gp + 2690 + ((u32)CLASS << 3)) == 31) {
                OF(1872 + i * 4) = OF(1096 + i * 16) / OF(432 + i * 4);
            } else {
                OF(1872 + i * 4) = OF(372) / g;
            }
        }

        /* longitudinal force */
        sl = OF(1088 + i * 16);
        if (!(sl <= FB(0x3EA00000)) || sl < FB(0xBEA00000)) {
            s32 neg = !(sl <= FB(0x3EA00000));
            f32 asl = neg ? sl : -sl, k, v;
            if (!(asl <= 6.25f)) {
                k = 1.0f;
                v = SF(1052);
            } else {
                f32 a = SF(1048);
                k = (asl - FB(0x3EA00000)) / FB(0x40BE0000);
                v = a - k * (a - SF(1052));
            }
            SF(912) = neg ? -v : v;
            vscale4(SPB(944), N, k * (SF(912) * grip));
            phys_body_add_force(B, SPB(944));
        } else {
            f32 v = SF(912);
            if (!(v <= lim2)) {
                SF(912) = -SF(1052);
            } else if (v < -lim2) {
                SF(912) = SF(1052);
            } else {
                f32 a = SF(1048);
                if (!(v <= a)) {
                    SF(912) = -(((v - a) * (SF(1052) - a)) / (lim2 - a));
                } else if (v < -a) {
                    SF(912) = ((-v - a) * (SF(1052) - a)) / (lim2 - a);
                } else {
                    f32 fz;
                    if (!(0.0f == sel)) {
                        o[2606] |= (u8)((16U << i) & 0xFF);
                    }
                    fz = (-(sl * SF(1048)) / FB(0x3EA00000)) * grip;
                    SF(912) = -v;
                    vscale4(SPB(944), N, fz);
                    phys_body_add_force(B, SPB(944));
                    SF(912) = SF(912) - (sl * SF(1048)) / FB(0x3EA00000);
                }
            }
        }

        SF(916) = -SF(916);
        OF(2256 + i * 4) = SF(916);
        SF(928) = *(f32 *)(N + 0) * SF(912);
        SF(932) = *(f32 *)(N + 4) * SF(912);
        SF(936) = *(f32 *)(N + 8) * SF(912);
        SW(940) = 0;
        {
            f32 h = OF(2576), wgt;
            if (h < FB(0x3F733333)) {
                wgt = 0.0f;
            } else {
                wgt = 1.0f - (1.0f - h) / FB(0x3D4CCCD0);
            }
            phys_body_add_force_scaled_torque(wgt * OF(2280), B, SPB(928), SPB(368 + i * 16));
            SF(928) = *(f32 *)(N + 32) * SF(920);
            SF(932) = *(f32 *)(N + 36) * SF(920);
            SF(936) = *(f32 *)(N + 40) * SF(920);
            phys_body_add_force_scaled_torque(wgt, B, SPB(928), SPB(368 + i * 16));
        }
        vadd4(SPB(528), SPB(928), SPB(528));
        SF(944) = *(f32 *)(N + 16) * SF(916);
        SF(948) = *(f32 *)(N + 20) * SF(916);
        SF(952) = *(f32 *)(N + 24) * SF(916);
        SW(956) = 0;
        phys_body_add_force_at_offset(B, SPB(944), SPB(368 + i * 16));
    }

    /* engine pitch from the deepest compression */
    if (o[1712] != 0) {
        f32 mx = 0.0f, f;
        for (i = 0; i < 4; i++) {
            if (!(SF(320 + i * 4) <= mx)) {
                mx = SF(320 + i * 4);
            }
        }
        if (!(mx <= 0.125f)) {
            if (!(mx <= 0.9375f)) {
                f = 1.0f;
            } else {
                f = (mx - 0.125f) / 0.8125f;
            }
            if (OW(2548) & 1) {
                u8 *snd = *(u8 **)(*(u8 **)(o + 2568) + 344);
                *(s32 *)(snd + 60) = (s32)(185.0f * f) + 70;
            }
        }
    }

    /* yaw assist */
    if (!(spd <= 0.0f)) {
        OF(1704) = (*(f32 *)(*(u8 **)(o + 12) + 120) * -OF(108)) / OF(416);
        {
            f32 k = __builtin_fabsf(OF(108));
            f32 g = *(f32 *)(ps2_gp - 2000);
            OF(1704) = OF(1704) - (g * (*(f32 *)(*(u8 **)(o + 12) + 112) * k)) / OF(416);
        }
        if (o[1712] != 0) {
            f32 yaw = OF(1704) - fdot3(B + 128, B + 176), g = OF(2544);
            u8 *geo;
            if (g < 1.0f) {
                u32 fl;
                if (g <= 0.0f) {
                    goto no_yaw;
                }
                fl = OW(2548);
                if ((fl & 0x400) || __builtin_fabsf(*(f32 *)(*(u8 **)(o + 12) + 120)) < FB(0x40403D22)) {
                    yaw = yaw * OF(2544);
                } else if ((fl & 0x08000000) && g < FB(0x3E4CCCCD)) {
                    yaw = yaw * (5.0f * g);
                }
            }
            yaw = (BF(308) * (yaw * ramp1)) / dt;
            geo = *(u8 **)(o + 16);
            if (*(s16 *)(geo + 160) > 0 && !(BF(340) <= 0.625f)) {
                u8 *b2 = *(u8 **)(o + 12);
                f32 d = fdot3(geo + 144, b2 + 192), ad = __builtin_fabsf(d);
                if (ad < FB(0x3F59999A) && d < 0.0f) {
                    vsub4(SPB(256), geo + 128, b2 + 208);
                    if (!(fdot3(SPB(256), *(u8 **)(o + 12) + 160) <= 0.0f)) {
                        ad = -ad;
                    }
                    if (BF(340) < 3.125f) {
                        ad = ad * (FB(0x3ECCCCCD) * (BF(340) - 0.625f));
                    }
                    yaw = yaw + (FB(0x43130F0E) * *(f32 *)(*(u8 **)(o + 12) + 308)) * ad;
                }
            }
            vscale4(SPB(256), B + 176, yaw);
            vadd4(B + 16, B + 16, SPB(256));
        }
    }
no_yaw:

    /* contact push-out */
    if (*(s16 *)SPB(576) != 0 && *(s16 *)(*(u8 **)(o + 16) + 240) == 0) {
        s32 n = *(s16 *)SPB(576);
        f32 cap, ten = 10.0f;
        if (n >= 2) {
            f32 inv = 1.0f / (f32)n;
            vscale4(SPB(560), SPB(560), inv);
            vscale4(SPB(544), SPB(544), inv);
        }
        vscale4(SPB(976), SPB(560), SF(580));
        SW(988) = 0;
        vadd4(B + 64, SPB(976), B + 64);
        __asm__("" : "+f"(ten));
        *(u32 *)(B + 324) |= 0x01000000U;
        cap = 2.0f * *(f32 *)(*(u8 **)(o + 12) + 352);
        for (i = 0; i < 4; i++) {
            f32 pen;
            if (!(SW(240) & (1U << i))) {
                continue;
            }
            if (o[641 + i * 2] == 1) {
                Q(SPB(992)) = Q(o + 704 + i * 16);
            } else if (!(OF(708 + i * 16) <= OF(772 + i * 16))) {
                Q(SPB(992)) = Q(o + 704 + i * 16);
            } else {
                Q(SPB(992)) = Q(o + 768 + i * 16);
            }
            pen = fdot3(o + 1024 + i * 16, SPB(992));
            if (pen < 0.0f) {
                f32 m = (pen * SF(432 + i * 4)) / ((FB(0x4000BCE5) * ten) * dt);
                if (!(m <= cap)) {
                    m = cap;
                }
                vscale4(SPB(960), SPB(992), m);
                phys_body_add_force_scaled_torque(1.0f, B, SPB(960), SPB(720 + i * 16));
            }
        }
        if (*(s16 *)SPB(576) >= 2 && *(u32 *)(ps2_gp + 13356) < 80) {
            u8 *poly;
            vadd4(SPB(1008), *(u8 **)(o + 12) + 208, SPB(544));
            track_query_ground(*(void **)(*(u8 **)(o + 16) + 12), SPB(1008), 0);
            poly = **(u8 ***)(*(u8 **)(o + 16) + 12);
            if (poly) {
                s32 kind = fx_get_surface_param(poly[11]);
                if (kind != -2 && *(u32 *)(o + 2320) != 0) {
                    vmadd4(SPB(1008), SPB(1008), *(u8 **)(o + 12) + 96, -dt);
                    fx_emitter_spawn_particles(*(u8 **)(o + 2320), kind, SPB(1008), 0, 10);
                }
            }
        }
    }

part_end:
    vadd4(o + 1760, o + 1728, o + 1744);
    vclamp(o + 1760, (void *)(ps2_gp - 32752), o + 1760, (void *)(ps2_gp - 32736));
    for (i = 0; i < 4; i++) {
        f32 v = OF(1760 + i * 4);
        if (v < FB(0x3E19999A)) {
            OW(1760 + i * 4) = 0;
        } else {
            OF(1760 + i * 4) = (v - FB(0x3E19999A)) / FB(0x3F59999A);
        }
    }
    for (i = 0; i < 4; i++) {
        u8 *src = *(u8 **)SPB(208) + i * 16;
        OF(1200 + i * 64) = *(f32 *)(src + 80);
        OF(1204 + i * 64) = *(f32 *)(src + 84) - OF(1904 + i * 4);
        OF(1208 + i * 64) = *(f32 *)(src + 88);
        OW(1212 + i * 64) = 0x3F800000U;
    }
    if (o[1712] == 0) {
        OF(2284) = OF(2284) + dt;
    } else {
        OW(2284) = 0;
    }
}
