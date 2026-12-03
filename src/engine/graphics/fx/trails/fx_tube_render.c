/* @orig func_001718F0 0x001718F0 */
#include "ps2types.h"

/*
 * func_001718F0: draws the boost/jump "tube" effect of an object: a 16-point cubic path from obj+0x40 to
 * obj+0x80 (raised by obj+0xD0 / obj+0xE4 / obj+0xE8), then a 7-vertex ring around each path point sent as a
 * 14-vertex strip through the strip renderer at *(gp-0x3DA0) (vtable at +12).
 *
 *   s1 = *(gp+0x3B0) camera block (matrices at +0 / +0x80 / +0x100 / +0x180, eye at +0x2F0)
 *   R  = *(gp-0x7B50) render state (matrices, GS register shadow words, draw slots)
 *
 * The VU0 work (microprogram 0x000 for the curve basis, ACC chains, vopmula/vopmsub cross products and the
 * vrsqrt normalise) is kept as inline asm so lanes and rounding match. The work buffers live at the original's
 * sp offsets (frame_parity: C $sp == original $sp): the strip descriptor at sp+0x240 and its colour table at
 * sp+0x2E0 are partly never written (colours 8/9 keep stale stack bytes and are brightened in place).
 */

extern void gs_ot_select_layer(s32 param);
extern void gs_ot_set_mode(u8 flag, f32 value);
extern u32 fx_tex_get_handle(s32 index);
extern u32 tex_bank_get(s32 index);
extern void camera_set_model_matrix(void *obj, const f32 *mtx);
extern void camera_update_frustum_planes(void *cam, const f32 *scale);
extern void render_load_matrix_block(void *obj);
extern void render_flush_dirty_state(void);
extern void gs_ot_add_copy(u32 arg0, u32 arg1);
extern void spr_vif_flush(void);
extern void gs_ot_add_ref(u32 src, u32 qwc);
extern void render_obj_draw(u8 *arg0, u32 *arg1);

typedef void (*strip_fn)(void *desc);

/* recomputed at each use (volatile "move", not "addiu $sp,N": the frame_parity pass rebases N($sp) offsets),
 * so GCC keeps no $sp-derived pointers in callee-saved registers and its save area stays below sp+0xA0 */
#define SPB(off)   ({ u8 *p_; p_ = (__typeof__(p_))__builtin_stack_address(); __asm__ volatile("" : "+r"(p_));   /* opaque $sp: no visible N($sp) for frame_parity */ p_ + (off); })
#define SPF(off)   ((f32 *)SPB(off))
#define RS()       (*(u8 **)(ps2_gp - 0x7B50))
#define RU64(off)  (*(u64 *)(RS() + (off)))
#define GPW(off)   (*(u32 *)(ps2_gp + (off)))

typedef union { f32 f; u32 u; } fbits;

static inline u32 fb(f32 f) { fbits b; b.f = f; return b.u; }

static inline void set_ident_or_copy(u8 *dst, const u8 *src)
{
    if (src == NULL) {
        f32 *m = (f32 *)dst;
        s32 i;
        for (i = 0; i < 16; i++) {
            m[i] = 0.0f;
        }
        m[0] = 1.0f; m[5] = 1.0f; m[10] = 1.0f; m[15] = 1.0f;
    } else {
        ((u128 *)dst)[0] = ((const u128 *)src)[0];
        ((u128 *)dst)[1] = ((const u128 *)src)[1];
        ((u128 *)dst)[2] = ((const u128 *)src)[2];
        ((u128 *)dst)[3] = ((const u128 *)src)[3];
    }
}

static inline void mark_dirty(u32 flag_off, u64 bit)
{
    RU64(0x600) |= bit;
    if (*(u8 *)(RS() + flag_off) != 1) {
        *(u8 *)(RS() + flag_off) = 1;
        RU64(0x600) |= bit;
    }
}

/* Account the packet built at R+0x574 (R+0x608 qwords) and advance the write pointer. */
static inline void flush_packet(void)
{
    if (*(u32 *)(RS() + 0x608) != 0) {
        gs_ot_add_copy(*(u32 *)(RS() + 0x574), *(u32 *)(RS() + 0x608));
        *(u32 *)(RS() + 0x610) = *(u32 *)(RS() + 0x610) + *(u32 *)(RS() + 0x608);
        *(u32 *)(RS() + 0x574) = *(u32 *)(RS() + 0x570) + *(u32 *)(RS() + 0x614) * 160000U +
                                 (*(u32 *)(RS() + 0x610) << 4);
        *(u32 *)(RS() + 0x608) = 0;
    }
}

/* d = M * v (M rows at m, VU0 ACC chain vmulax / vmadday / vmaddaz / vmaddw) */
static inline void vu_mat_vec(void *d, const void *m, const void *v)
{
    const f32 *M = (const f32 *)m, *V = (const f32 *)v;
    f32 r[4];
    for (int k = 0; k < 4; k++)
        r[k] = ((M[k] * V[0] + M[4 + k] * V[1]) + M[8 + k] * V[2]) + M[12 + k] * V[3];
    f32 *D = (f32 *)d;
    D[0] = r[0]; D[1] = r[1]; D[2] = r[2]; D[3] = r[3];
}

/* d = a - b */
static inline void vu_sub(void *d, const void *a, const void *b)
{
    const f32 *A = (const f32 *)a, *B = (const f32 *)b;
    f32 r0 = A[0] - B[0], r1 = A[1] - B[1], r2 = A[2] - B[2], r3 = A[3] - B[3];
    f32 *D = (f32 *)d;
    D[0] = r0; D[1] = r1; D[2] = r2; D[3] = r3;
}

/* d.xyz = a x b (vopmula / vopmsub), d.w = vf11.w - vf11.w */
static inline void vu_cross(void *d, const void *a, const void *b)
{
    const f32 *A = (const f32 *)a, *B = (const f32 *)b;
    f32 x = A[1] * B[2] - B[1] * A[2];
    f32 y = A[2] * B[0] - B[2] * A[0];
    f32 z = A[0] * B[1] - B[0] * A[1];
    f32 *D = (f32 *)d;
    D[0] = x; D[1] = y; D[2] = z; D[3] = 0.0f;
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

/* d = p + (a * s + b * t)  (vmulax / vmaddx, then vadd) via the scratch qword at tmp */
static inline void vu_ring_point(void *d, const void *p, const void *a, const void *b, f32 s, f32 t, void *tmp)
{
    const f32 *A = (const f32 *)a, *B = (const f32 *)b, *P = (const f32 *)p;
    f32 *T = (f32 *)tmp, *D = (f32 *)d;
    f32 t0 = A[0] * s + B[0] * t, t1 = A[1] * s + B[1] * t, t2 = A[2] * s + B[2] * t, t3 = A[3] * s + B[3] * t;
    T[0] = t0; T[1] = t1; T[2] = t2; T[3] = t3;
    f32 r0 = P[0] + t0, r1 = P[1] + t1, r2 = P[2] + t2, r3 = P[3] + t3;
    D[0] = r0; D[1] = r1; D[2] = r2; D[3] = r3;
}

/* colour entry: r = g = b = v (b |= 1), a = alpha */
static inline void set_colour(s32 i, s32 v, u8 alpha)
{
    u8 *c = SPB(0x2E0 + i * 4);
    c[2] = (u8)v;
    c[1] = (u8)v;
    c[0] = (u8)v;
    c[2] = c[2] | 1;
    c[3] = alpha;
}

void fx_tube_render(u8 *obj)
{
    u8 *cam;
    u8 *s3;
    u8 *tex;
    u8 *pal;
    u32 saved32;
    s32 i;
    f32 t, step;

    cam = *(u8 **)(ps2_gp + 0x3B0);
    s3 = *(u8 **)(ps2_gp - 0x3DA0);
    step = 0.0666666701f;   /* 0x3D888889, 1/15 */

    /* control points: P0 = obj+0x40, P1 = P0 raised, P2 = P3 lowered, P3 = obj+0x80 */
    *(u128 *)SPB(0xE0) = *(u128 *)(obj + 0x40);
    *(u128 *)SPB(0x110) = *(u128 *)(obj + 0x80);
    *SPF(0xF0) = *SPF(0xE0);
    *SPF(0xF8) = *SPF(0xE8);
    *SPF(0xF4) = *(f32 *)(obj + 0xD0) + (*SPF(0xE4) + *(f32 *)(obj + 0xE4));
    *(u32 *)SPB(0xFC) = 0x3F800000U;
    *SPF(0x100) = *SPF(0x110);
    *SPF(0x108) = *SPF(0x118);
    *SPF(0x104) = (*SPF(0x114) - *(f32 *)(obj + 0xE8)) - *(f32 *)(obj + 0xD0);
    *(u32 *)SPB(0x10C) = 0x3F800000U;
    *(u128 *)SPB(0x120) = *(u128 *)SPB(0xE0);
    *(u128 *)SPB(0x210) = *(u128 *)SPB(0x110);

    /* sp+0xA0 = control points * basis (gp-0x6620), VU0 microprogram 0x000 */
    {   /* VU0 microprogram 0x0 (4x4 product, rows): D[r] = ((B0*A[r].x + B1*A[r].y) + B2*A[r].z) + B3*A[r].w */
        const f32 *A_ = (const f32 *)(ps2_gp - 0x6620), *B_ = (const f32 *)(SPB(0xE0));
        f32 *D_ = (f32 *)(SPB(0xA0));   /* D does not overlap A or B at these call sites */
        for (int r_ = 0; r_ < 4; r_++)
            for (int k_ = 0; k_ < 4; k_++)
                D_[r_ * 4 + k_] = ((B_[k_] * A_[r_ * 4] + B_[4 + k_] * A_[r_ * 4 + 1]) + B_[8 + k_] * A_[r_ * 4 + 2])
                                  + B_[12 + k_] * A_[r_ * 4 + 3];
        /* the original leaves B's last row in vf8; 0013A6D0 reads a stale vf8.w */
        __asm__ volatile("lqc2 $vf8,48(%0)" : : "r"(B_) : "memory");
    }

    /* path points 1..14: (1, t, t^2, t^3) through the coefficient matrix */
    *(u32 *)SPB(0x220) = 0x3F800000U;
    t = step;
    for (i = 1; i < 15; i++) {
        f32 t2 = t * t;
        *SPF(0x224) = t;
        *SPF(0x228) = t2;
        *SPF(0x22C) = t2 * t;
        vu_mat_vec(SPB(0x120 + i * 16), SPB(0xA0), SPB(0x220));
        t = t + step;
    }

    gs_ot_select_layer(1);
    vu_mat_vec(SPB(0x230), cam + 0x180, obj + 0x40);
    gs_ot_set_mode(0, *SPF(0x238));

    /* alpha blend / test state */
    RU64(0x590) = (obj[0xF4] == 128) ? 536 : 600;
    *(u8 *)(RS() + 0x5A0) = *(u8 *)(RS() + 0x5A0) & 0xFE;
    RU64(0x600) |= 0x20000;

    /* TEX0 / CLAMP / TEX1 shadow words for both contexts */
    tex = (u8 *)fx_tex_get_handle(1);
    pal = *(u8 **)(tex_bank_get(0) + 16) + (s32)*(s8 *)(tex + 68) * 12;
    {
        u64 tex0, clamp, tex1, w;
        u32 f1, f2;

        w = (u64)(s64)*(s16 *)(tex + 8) | ((u64)(s64)*(s16 *)(tex + 10) << 14);
        w = ((u64)(s64)*(s8 *)(tex + 48) << 20) | w;
        w = ((u64)(s64)*(s8 *)(tex + 66) << 26) | w;
        w = ((u64)(s64)*(s8 *)(tex + 67) << 30) | w;
        w = w | (4ULL << 32);
        w = ((u64)(s64)*(s16 *)(pal + 6) << 37) | w;
        w = ((u64)(s64)*(s16 *)(pal + 10) << 51) | w;
        tex0 = w | (1ULL << 61);

        f2 = (*(s8 *)(tex + 71) & 2) ? 1 : 0;
        f1 = (*(s8 *)(tex + 71) & 1) ? 1 : 0;
        clamp = (u64)f1 | ((u64)f2 << 2);

        w = (u64)(s64)*(s16 *)(tex + 20) | ((u64)(s64)*(s16 *)(tex + 22) << 14);
        w = ((u64)(s64)*(s16 *)(tex + 32) << 20) | w;
        w = ((u64)(s64)*(s16 *)(tex + 34) << 34) | w;
        w = ((u64)(s64)*(s16 *)(tex + 44) << 40) | w;
        tex1 = ((u64)(s64)*(s16 *)(tex + 46) << 54) | w;

        RU64(0x310) = tex0;
        RU64(0x2F0) = clamp;
        RU64(0x300) = tex1;
        *(u32 *)(RS() + 0x338) = 1;
        RU64(0x330) |= 0x10000;
        RU64(0x3D0) = tex0;
        RU64(0x3B0) = clamp;
        RU64(0x3C0) = tex1;
        *(u32 *)(RS() + 0x3F8) = 1;
        RU64(0x3F0) |= 0x10000;
        RU64(0x280) = 68;
        RU64(0x330) |= 0x40000;
        RU64(0x340) = 68;
        RU64(0x3F0) |= 0x40000;
    }
    *(u32 *)(RS() + 0x588) = 0;
    RU64(0x600) |= 0x100;
    *(u32 *)(RS() + 0x58C) = 0;
    RU64(0x600) |= 0x200;

    camera_set_model_matrix(NULL, NULL);
    set_ident_or_copy(RS(), cam);
    mark_dirty(0x40, 1);
    set_ident_or_copy(RS() + 0x50, cam + 0x80);
    mark_dirty(0x90, 2);
    set_ident_or_copy(RS() + 0xF0, cam + 0x100);
    mark_dirty(0x130, 8);
    camera_update_frustum_planes(cam, NULL);
    render_load_matrix_block(cam);
    RU64(0x600) |= 0x80000000ULL;
    render_flush_dirty_state();
    flush_packet();

    if (*(u32 *)(ps2_gp - 0x65E0) != *(u32 *)(ps2_gp - 0x236C)) {
        f32 u, v, ring, grow;
        f32 cdark, clight;
        s32 k;

        GPW(0xFF8) = GPW(0xFF8) ^ 1;
        GPW(0xFFC) = 0x220930U + GPW(0xFF8) * 16000U;
        spr_vif_flush();
        s3[16] = 1;
        *(u32 *)(s3 + 12) = 0x1ED900U;
        ((void (*)(void))**(u32 **)(s3 + 12))();
        *(u32 *)SPB(0x45C) = *(u32 *)(s3 + 36);
        saved32 = *(u32 *)(s3 + 32);
        *(u32 *)(s3 + 32) = GPW(0xFFC);
        *(u32 *)(s3 + 36) = 1000;
        ((strip_fn)(*(u32 **)(s3 + 12))[3])(SPB(0x240));

        /* strip descriptor: 14 vertices, uv at sp+0x270, colours at sp+0x2E0, positions at sp+0x320 */
        *(u8 **)SPB(0x260) = SPB(0x270);
        *(u8 **)SPB(0x264) = SPB(0x2E0);
        *(u8 **)SPB(0x25C) = SPB(0x320);
        *(u32 *)SPB(0x240) = 14;
        set_colour(7, 128, obj[0xF4]);
        set_colour(6, 128, obj[0xF4]);

        u = 0.0f;
        v = 0.0f;
        for (k = 0; k < 14; k++) {
            *SPF(0x270 + k * 8) = u + *(f32 *)(ps2_gp + 0xFF4);
            *SPF(0x274 + k * 8) = v;
            if (v == 0.0f) {
                v = 1.0f;
            } else {
                u = u + 0.0833333358f;   /* 0x3DAAAAAB, 1/12 */
                v = 0.0f;
            }
        }

        cdark = 0.0f;
        clight = 64.0f;
        for (k = 1; k < 3; k++) {
            set_colour(2 * k, (s32)cdark, obj[0xF4]);
            *(u32 *)SPB(0x2E0 + (2 * k + 1) * 4) = *(u32 *)SPB(0x2E0 + 2 * k * 4);
            set_colour(13 - 2 * k, (s32)clight, obj[0xF4]);
            cdark = cdark + 42.6666679f;    /* 0x422AAAAB */
            clight = clight + 21.3333340f;  /* 0x41AAAAAB */
            *(u32 *)SPB(0x2E0 + (12 - 2 * k) * 4) = *(u32 *)SPB(0x2E0 + (13 - 2 * k) * 4);
        }
        *(u32 *)SPB(0x2E0) = 0x10000;
        *(u32 *)SPB(0x2E4) = 0x10000;
        *(u32 *)SPB(0x314) = 0x10000;
        *(u32 *)SPB(0x310) = 0x10000;

        grow = ps2_sqrtf(ps2_sqrtf(*(f32 *)(obj + 0xF0) - *(f32 *)(obj + 0xEC))) / 16.0f;
        ring = 0.0f;
        for (k = 0; k < 16; k++) {
            s32 odd = k & 1;
            s32 j;
            u8 *pt = SPB(0x120 + k * 16);

            if (k < 15) {
                ring = grow * (f32)k;
                ring = ring * ring;
                ring = ring * ring;
                ring = ring + *(f32 *)(obj + 0xEC);
            }
            vu_sub(SPB(0x420), cam + 0x2F0, pt);
            if (k < 15) {
                vu_sub(SPB(0x430), SPB(0x130 + k * 16), pt);
                vu_cross(SPB(0x400), SPB(0x430), SPB(0x420));
                vu_norm4(SPB(0x400), SPB(0x400));
                vu_cross(SPB(0x410), SPB(0x400), SPB(0x430));
                vu_norm4(SPB(0x410), SPB(0x410));
            }
            for (j = 0; j < 7; j++) {
                f32 s = ((f32 *)(ps2_gp + 0x1010))[j] * ring;
                f32 c = ((f32 *)(ps2_gp + 0x1030))[j] * ring;
                vu_ring_point(SPB(0x320 + (2 * j + odd) * 16), SPB(0x120 + k * 16), SPB(0x400), SPB(0x410),
                              s, c, SPB(0x440));
            }
            if (k > 0) {
                if (k >= 3) {
                    for (j = 1; j < 6; j++) {
                        u8 *col = SPB(0x2E0 + (2 * j + odd) * 4);
                        col[0] = col[0] + 13;
                        col[1] = col[1] + 13;
                        col[2] = col[2] + 13;
                        col[2] = col[2] | 1;
                        if (col[0] >= 129) {
                            col[0] = 128;
                        }
                        if (col[1] >= 129) {
                            col[1] = 128;
                        }
                        if (col[2] >= 129) {
                            col[2] = 129;
                        }
                    }
                }
                ((strip_fn)(*(u32 **)(s3 + 12))[1])(SPB(0x240));
            }
        }

        spr_vif_flush();
        GPW(0x1000) = (u32)((s32)(*(u32 *)(s3 + 32) - GPW(0xFFC)) / 16);
        *(u32 *)(s3 + 32) = saved32;
        *(u32 *)(s3 + 36) = *(u32 *)SPB(0x45C);
        *(u32 *)(ps2_gp - 0x65E0) = *(u32 *)(ps2_gp - 0x236C);
    }

    gs_ot_add_ref(GPW(0xFFC), GPW(0x1000));
    render_flush_dirty_state();
    flush_packet();
    for (i = 3; i >= 0; i--) {
        render_obj_draw(obj + 256 + (3 - i) * 144, (u32 *)cam);
    }
}
