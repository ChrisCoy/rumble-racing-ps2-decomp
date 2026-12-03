/* @orig func_0015ADB0 0x0015ADB0 */
#include "ps2types.h"

/*
 * func_0015ADB0: chase-camera / follow-point integrator (obj->fn20 of 0015BB90 objects).
 *
 *   a0 = obj, f12 = dt.  idx = obj+0x40 selects a 20-byte entry of the target table at gp+0x5B4:
 *     +0 A (flags at +28, bit 0x04000000 = "locked"), +4 B (target frame: +16 up, +32 dir, +48 position,
 *     rows by obj+0xC4), +8 C (desired offset).
 *   obj+0 -> owner: +0x2F0 camera position, +0x2C0 look matrix, +0x5D4 attached vehicle.
 *
 * Every vector op is a VU0 macro instruction in the original (vaddax/vmaddx ACC chains, vsub/vadd/vmulx, the
 * vrsqrt normalise) and the scalar lengths are mula/madd/adda chains; both are kept as inline asm so lanes and
 * rounding match. The work vectors live at the original's sp offsets (frame_parity: C $sp == original $sp)
 * because some paths read lanes this function never wrote (sp+0x60 when A has no shape, sp+0x6C, sp+0xD0).
 */

extern s32 track_ai_get_node_dir(f32 *point, f32 *out_dir);
extern s32 cam_collide_sphere_obb(void *a, void *b, f32 *out_vec, f32 *out_depth);
extern s32 cam_resolve_world_collision(f32 f12, void *obj, const f32 *target, s32 flag);
extern void camera_build_lookat_basis(const f32 *eye, const f32 *at, f32 *mat);
extern void *track_raycast_walls(const f32 *p0, const f32 *p1, f32 *out_normal);

/* recomputed at each use (volatile) so GCC keeps no $sp-derived pointers in callee-saved registers: its own save
 * area must stay below sp+0x50. ("move", not "addiu $sp,N": the frame_parity pass rebases N($sp) offsets.) */
#define SPB(off)   ({ u8 *p_; p_ = (__typeof__(p_))__builtin_stack_address(); __asm__ volatile("" : "+r"(p_));   /* opaque $sp: no visible N($sp) for frame_parity */ (f32 *)(p_ + (off)); })
#define ENT(idx)   ((u8 **)(ps2_gp + 0x5B4 + (idx) * 20))
#define LOCKED(a)  (*(u32 *)((u8 *)(a) + 28) & 0x04000000U)

typedef union { f32 f; u32 u; } fbits;

static inline u32 fb(f32 f) { fbits b; b.f = f; return b.u; }

/* d = a - b */
static inline void vu_sub(void *d, const void *a, const void *b)
{
    const f32 *A = (const f32 *)a, *B = (const f32 *)b;
    f32 r0 = A[0] - B[0], r1 = A[1] - B[1], r2 = A[2] - B[2], r3 = A[3] - B[3];
    f32 *D = (f32 *)d;
    D[0] = r0; D[1] = r1; D[2] = r2; D[3] = r3;
}

/* d = a + b */
static inline void vu_add(void *d, const void *a, const void *b)
{
    const f32 *A = (const f32 *)a, *B = (const f32 *)b;
    f32 r0 = A[0] + B[0], r1 = A[1] + B[1], r2 = A[2] + B[2], r3 = A[3] + B[3];
    f32 *D = (f32 *)d;
    D[0] = r0; D[1] = r1; D[2] = r2; D[3] = r3;
}

/* d = a * s */
static inline void vu_mulx(void *d, const void *a, f32 s)
{
    const f32 *A = (const f32 *)a;
    f32 r0 = A[0] * s, r1 = A[1] * s, r2 = A[2] * s, r3 = A[3] * s;
    f32 *D = (f32 *)d;
    D[0] = r0; D[1] = r1; D[2] = r2; D[3] = r3;
}

/* d = (a + 0) + b * s  (ACC chain) */
static inline void vu_madd(void *d, const void *a, const void *b, f32 s)
{
    const f32 *A = (const f32 *)a, *B = (const f32 *)b;
    f32 r0 = A[0] + B[0] * s, r1 = A[1] + B[1] * s, r2 = A[2] + B[2] * s, r3 = A[3] + B[3] * s;
    f32 *D = (f32 *)d;
    D[0] = r0; D[1] = r1; D[2] = r2; D[3] = r3;
}

/* d.xyz = a.xyz * s, d.w = a.w */
static inline void vu_mulx_xyz(void *d, const void *a, f32 s)
{
    const f32 *A = (const f32 *)a;
    f32 r0 = A[0] * s, r1 = A[1] * s, r2 = A[2] * s, r3 = A[3];
    f32 *D = (f32 *)d;
    D[0] = r0; D[1] = r1; D[2] = r2; D[3] = r3;
}

/* d = a * rsqrt(a.x^2 + a.y^2 + a.z^2 + a.w^2) */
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
static inline void vu_norm4(void *d, const void *a)
{
    const f32 *A = (const f32 *)a;
    f32 n = ((A[0] * A[0] + A[1] * A[1]) + A[2] * A[2]) + A[3] * A[3];
    f32 q = vu_rsqrt(n);
    f32 r0 = A[0] * q, r1 = A[1] * q, r2 = A[2] * q, r3 = A[3] * q;
    f32 *D = (f32 *)d;
    D[0] = r0; D[1] = r1; D[2] = r2; D[3] = r3;   /* VU0 vmul/vadd/vrsqrt/vmulq.xyzw */
}

/* a*a + b*b  (mula / madd) */
static inline f32 fpu_sq2(f32 a, f32 b)
{
    return a * a + b * b;
}

/* (x*x + y*y) + z*z  (mul, mul, adda, madd) */
static inline f32 fpu_sq3(f32 x, f32 y, f32 z)
{
    return (x * x + y * y) + z * z;
}

/* ((a.z*b.z) + (a.x*b.x + a.y*b.y)) + a.w*b.w  (mul, mula, madd, adda, madd) */
static inline f32 fpu_dot4(const f32 *a, const f32 *b)
{
    /* was mul t1 = a2*b2; mula a0*b0; madd t2 = acc + a1*b1; adda t1 + t2; madd acc + a3*b3 */
    f32 t1 = a[2] * b[2];
    f32 t2 = a[0] * b[0] + a[1] * b[1];
    return (t1 + t2) + a[3] * b[3];
}

void cam_chase_update(u8 *obj, f32 dt)
{
    u8 *owner;
    u8 *A;
    u8 *B;
    f32 *cam;
    s32 idx;
    s32 follow;
    f32 k188, len, stiff;
    f32 off_x, off_y, off_z;

    if (*(u8 **)obj == NULL || ENT(*(s32 *)(obj + 0x40))[1] == NULL) {
        goto done;
    }
    idx = *(s32 *)(obj + 0x40);
    A = ENT(idx)[0];
    follow = (*(u16 *)(obj + 0xC6) & 1) ? 1 : 0;
    off_x = *(f32 *)(obj + 0xB0);
    off_y = *(f32 *)(obj + 0xB4);
    off_z = *(f32 *)(obj + 0xB8);
    *(u128 *)SPB(0xC0) = *(u128 *)(*(u8 **)obj + 0x2F0);

    /* spring weight */
    if (LOCKED(A)) {
        k188 = *(f32 *)(obj + 0xBC);
        *(u32 *)(obj + 0xC8) = 0;
    } else {
        f32 blend = *(f32 *)(obj + 0xC8);
        if (blend == 1.0f) {
            k188 = *(f32 *)(obj + 0xBC);
        } else {
            k188 = follow ? blend * *(f32 *)(obj + 0xBC) : *(f32 *)(obj + 0xBC);
            blend = *(f32 *)(obj + 0xC8) + 0.5f * dt;
            *(f32 *)(obj + 0xC8) = blend;
            if (!(blend <= 1.0f)) {
                *(u32 *)(obj + 0xC8) = 0x3F800000U;
            }
        }
    }

    /* look-at target -> sp+0x60 */
    if (!follow && LOCKED(A)) {
        u8 *e = ENT(*(s32 *)(obj + 0x40))[0];
        s32 use_dir = 1;
        if (e != NULL) {
            u8 *shape = *(u8 **)(e + 12);
            len = ps2_sqrtf(fpu_sq2(*(f32 *)(shape + 96), *(f32 *)(shape + 104)));
            *(u128 *)SPB(0x60) = *(u128 *)(ENT(*(s32 *)(obj + 0x40))[1] + 48);
            if (len <= 0.625f) {
                use_dir = track_ai_get_node_dir((f32 *)(*(u8 **)(e + 12) + 208), SPB(0x70)) != 0;
            }
        }
        if (use_dir) {
            vu_norm4(SPB(0x70), ENT(*(s32 *)(obj + 0x40))[2]);
        }
        vu_madd(SPB(0x60), SPB(0x60), SPB(0x70), off_x);
        *SPB(0x64) = *SPB(0x64) + off_y;
    } else {
        B = ENT(*(s32 *)(obj + 0x40))[1];
        vu_madd(SPB(0x60), B + 48, B + ((u32)*(u16 *)(obj + 0xC4) << 4), off_x);
        vu_madd(SPB(0x60), SPB(0x60), ENT(*(s32 *)(obj + 0x40))[1] + 16, off_y);
        *(u32 *)SPB(0x6C) = 0x3F800000U;
        if (!LOCKED(A)) {
            const f32 *c = (const f32 *)ENT(*(s32 *)(obj + 0x40))[2];
            len = ps2_sqrtf(fpu_sq3(c[0], c[1], c[2]));
            if (len < 1.5018656253814697f /* 0x3FC03D22 */) {
                B = ENT(*(s32 *)(obj + 0x40))[1];
                vu_madd(SPB(0x70), B + 48, B + ((u32)*(u16 *)(obj + 0xC4) << 4), off_x);
                if (track_raycast_walls((f32 *)(ENT(*(s32 *)(obj + 0x40))[1] + 48), SPB(0x70), NULL) != NULL) {
                    k188 = 0.0f;
                }
            }
        }
    }

    /* camera position relative to the target: clamp distance */
    owner = *(u8 **)obj;
    vu_sub(SPB(0x50), owner + 0x2F0, ENT(*(s32 *)(obj + 0x40))[1] + 48);
    len = ps2_sqrtf(fpu_dot4(SPB(0x50), SPB(0x50)));
    if (!(len <= 9.99999997e-7f /* 0x358637BD */)) {
        vu_mulx(SPB(0x50), SPB(0x50), 1.0f / len);
    }
    if (follow) {
        vu_mulx(SPB(0x70), SPB(0x50), *(f32 *)(obj + 0xA0));
        vu_add(*(u8 **)obj + 0x2F0, ENT(*(s32 *)(obj + 0x40))[1] + 48, SPB(0x70));
    } else if (len < 0.9375f) {
        vu_mulx(SPB(0x70), SPB(0x50), 0.9375f);
        vu_add(*(u8 **)obj + 0x2F0, ENT(*(s32 *)(obj + 0x40))[1] + 48, SPB(0x70));
    }

    /* look-target spring force -> sp+0x90 */
    vu_sub(SPB(0x80), SPB(0x60), *(u8 **)obj + 0x2F0);
    len = ps2_sqrtf(fpu_sq3(*SPB(0x80), *SPB(0x84), *SPB(0x88)));
    if (!(len <= 3.125f)) {
        vu_mulx_xyz(SPB(0x80), SPB(0x80), 1.25f / len);
    }
    vu_mulx(SPB(0x90), SPB(0x80), k188);

    stiff = *(f32 *)(obj + 0xC0);
    {
        u8 *veh = *(u8 **)(*(u8 **)obj + 0x5D4);
        u8 *other;
        if (veh != NULL && (other = *(u8 **)(veh + 240)) != NULL &&
            (other[198] == 1 || other[198] == 7)) {
            u8 surf = *(u8 *)(ps2_gp + 0xA82 +
                              ((u32)*(u8 *)(*(u8 **)(*(u8 **)(other + 168) + 2568) + 311) << 3));
            f32 push, gain;
            s32 ok = 1;
            if (surf == 31) {
                push = 100.0f;
                gain = 1.0f;
            } else if (surf == 32) {
                push = 2000.0f;
                gain = 3.5f;
            } else {
                ok = 0;
                push = gain = 0.0f;
            }
            if (ok) {
                veh = *(u8 **)(*(u8 **)obj + 0x5D4);
                if (cam_collide_sphere_obb(veh, *(u8 **)(veh + 240), SPB(0xD0), SPB(0xFC)) != 0) {
                    vu_mulx(SPB(0xD0), SPB(0xD0), push);
                    vu_add(SPB(0x90), SPB(0x90), SPB(0xD0));
                    stiff = stiff * gain;
                }
            }
        }
    }

    if (!follow) {
        vu_sub(SPB(0x70), ENT(*(s32 *)(obj + 0x40))[2], obj + 0x90);
        vu_madd(SPB(0x90), SPB(0x90), SPB(0x70), 1.0f);
    }

    /* integrate velocity (obj+0x90) and position */
    vu_mulx(SPB(0x70), obj + 0x90, dt);
    vu_add(SPB(0xB0), *(u8 **)obj + 0x2F0, SPB(0x70));
    vu_mulx(SPB(0x90), SPB(0x90), dt);
    vu_sub(SPB(0xA0), *(u8 **)obj + 0x2F0, SPB(0xB0));
    vu_mulx(SPB(0xA0), SPB(0xA0), stiff);
    vu_add(SPB(0x90), SPB(0x90), SPB(0xA0));
    vu_add(obj + 0x90, obj + 0x90, SPB(0x90));
    vu_mulx(SPB(0x70), obj + 0x90, dt);
    if (!LOCKED(ENT(*(s32 *)(obj + 0x40))[0]) || !follow) {
        vu_add(*(u8 **)obj + 0x2F0, SPB(0xB0), SPB(0x70));
    }

    /* re-clamp the camera distance */
    vu_sub(SPB(0x50), *(u8 **)obj + 0x2F0, ENT(*(s32 *)(obj + 0x40))[1] + 48);
    len = ps2_sqrtf(fpu_dot4(SPB(0x50), SPB(0x50)));
    if (!(len <= 9.99999997e-7f)) {
        vu_mulx(SPB(0x50), SPB(0x50), 1.0f / len);
    }
    if (follow) {
        idx = *(s32 *)(obj + 0x40);
        if (*(u16 *)(obj + 0xC4) == 2 && ENT(idx)[1] != NULL &&
            (ENT(idx)[0] == NULL || !LOCKED(ENT(idx)[0]))) {
            const f32 *dir;
            f32 d;
            B = ENT(*(s32 *)(obj + 0x40))[1];
            dir = (const f32 *)(B + 32);
            d = fpu_dot4(SPB(0x50), dir);
            if ((*(u16 *)(obj + 0xC6) & 2) && !(d <= -0.8125f)) {
                vu_mulx(SPB(0xE0), B + 32, d);
                vu_sub(SPB(0x50), SPB(0x50), SPB(0xE0));
                vu_mulx(SPB(0xE0), ENT(*(s32 *)(obj + 0x40))[1] + 32, -0.8125f);
                vu_add(SPB(0x50), SPB(0x50), SPB(0xE0));
                vu_norm4(SPB(0x50), SPB(0x50));
            }
        }
        vu_mulx(SPB(0x70), SPB(0x50), *(f32 *)(obj + 0xA0));
        vu_add(*(u8 **)obj + 0x2F0, ENT(*(s32 *)(obj + 0x40))[1] + 48, SPB(0x70));
    } else if (len < 0.9375f) {
        vu_mulx(SPB(0x70), SPB(0x50), 0.9375f);
        vu_add(*(u8 **)obj + 0x2F0, ENT(*(s32 *)(obj + 0x40))[1] + 48, SPB(0x70));
    } else if (!(len <= 3.75f)) {
        vu_madd(*(u8 **)obj + 0x2F0, ENT(*(s32 *)(obj + 0x40))[1] + 48, SPB(0x50), 3.75f);
    }

    cam_resolve_world_collision(off_y, obj, (f32 *)(ENT(*(s32 *)(obj + 0x40))[1] + 48), 1);
    *(u128 *)SPB(0x70) = *(u128 *)(ENT(*(s32 *)(obj + 0x40))[1] + 48);
    *SPB(0x74) = *SPB(0x74) + off_z;
    owner = *(u8 **)obj;
    camera_build_lookat_basis((f32 *)(owner + 0x2F0), SPB(0x70), (f32 *)(owner + 0x2C0));
    *(u128 *)(obj + 0x30) = *(u128 *)ENT(*(s32 *)(obj + 0x40))[2];

done:
    *(f32 *)(obj + 0x14) = *(f32 *)(obj + 0x10);
    *(f32 *)(obj + 0x1C) = *(f32 *)(obj + 0x18);
}
