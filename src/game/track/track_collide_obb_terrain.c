/* @orig func_00163400 0x00163400 */
#include "ps2types.h"

/*
 * func_00163400: oriented box vs terrain polygons (collision contacts).
 *
 *   a0 = box orientation matrix (4 rows), a1 = box centre, a2 = box half-extents, a3 = contact output (64 B each).
 *   Returns the number of contacts written (at most 8).
 *
 * 1. VU0 0x848 builds the 8 box corners (vf20-vf27, kept for step 4) and their AABB (vf18 min / vf19 max).
 * 2. The AABB selects terrain grid cells; each polygon not yet flagged (byte 7 bit 7) is queued (max 64).
 * 3. VU0 0xAD0 prepares the box axes (vf1-3, vf5-7) scaled by the half-extents.
 * 4. Per polygon a slab is built (centre, half-axis, normal) and VU0 0x3B8 runs the separating-axis test; it is
 *    software-pipelined: the result (vi1) of polygon i is read while polygon i+1 is prepared, and VU0 0xA00 then
 *    produces the contact (vf15 / vf17) from the box corners.
 *
 * The four VU0 microprograms are C now. They were disassembled from the game's microcode (identical in every
 * sample) and translated lane by lane in their exact operation order:
 *   0x848  corners P = centre +- half, W = ((M0*P.x + M1*P.y) + M2*P.z) + M3; AABB = MINI / MAX over the 8 W.
 *   0xAD0  A = M0..M2 (xyz) scaled by half.x/y/z (w kept); T = transpose of A (T[i].w = A[i].w).
 *          (After 6 instruction pairs it runs into zeroed microcode memory, wraps to 0x0 and runs that program,
 *          whose vf9..vf12 results are dead: they are reloaded before 0x3B8.)
 *   0x3B8  separating-axis test over 10 axes (slab normal, A0..A2, e12 x A[k], e13 x A[k]); an axis separates when
 *          the sign bit of r = (W.x + W.y) + K.x * W.z is set (FMAND on the MAC Sx flag), giving vi1 = 0, else 1.
 *   0xA00  t_k = (W_k - P) * N; contact rows (t.x + t.z / t.z + t.x per corner).
 * The VU state lives in C locals. The work buffers live at the original's sp offsets (frame_parity:
 * C $sp == original $sp), because the original reads lanes this function never writes (stale stack, e.g.
 * sp+0x2BC / sp+0x304).
 */

#define SPB(off) (sp_base + (off))

typedef union { f32 f; u32 u; s32 s; } vk_w;
/* VU MINI / MAX: sign-magnitude compare on the raw words (PCSX2 fp_min / fp_max) */
static inline f32 vk_mini(f32 a, f32 b)
{
    vk_w A, B;
    A.f = a; B.f = b;
    if (A.s < 0 && B.s < 0) return A.s > B.s ? a : b;
    return A.s < B.s ? a : b;
}
static inline f32 vk_max(f32 a, f32 b)
{
    vk_w A, B;
    A.f = a; B.f = b;
    if (A.s < 0 && B.s < 0) return A.s < B.s ? a : b;
    return A.s > B.s ? a : b;
}
static inline u32 vk_sign(f32 x)
{
    vk_w X;
    X.f = x;
    return X.u >> 31;
}
/* one 0x3B8 axis: 1 when it separates (sign of r set) */
static inline u32 vk_axis(const f32 *ax, const f32 *r9, const f32 *r10, const f32 *r11, const f32 (*A)[3],
                          const f32 *K)
{
    f32 u0 = (r9[0] * ax[0] + r10[0] * ax[1]) + r11[0] * ax[2];
    f32 u1 = (r9[1] * ax[0] + r10[1] * ax[1]) + r11[1] * ax[2];
    f32 u2 = (r9[2] * ax[0] + r10[2] * ax[1]) + r11[2] * ax[2];
    /* V = T * axis with T (vf1..vf3) = transpose of A, i.e. V[l] = A[l] . axis. 0xAD0 builds some T lanes as
       0 + x (-0 -> +0); that never changes r, because every V lane goes through ABS */
    f32 v0 = (A[0][0] * ax[0] + A[0][1] * ax[1]) + A[0][2] * ax[2];
    f32 v1 = (A[1][0] * ax[0] + A[1][1] * ax[1]) + A[1][2] * ax[2];
    f32 v2 = (A[2][0] * ax[0] + A[2][1] * ax[1]) + A[2][2] * ax[2];
    u0 = __builtin_fabsf(u0); u1 = __builtin_fabsf(u1); u2 = __builtin_fabsf(u2);
    v0 = __builtin_fabsf(v0); v1 = __builtin_fabsf(v1); v2 = __builtin_fabsf(v2);
    u2 = K[2] - u2;
    v0 = v0 + u0; v1 = v1 + u1; v2 = v2 + u2;
    return vk_sign((v0 + v1) + K[0] * v2);
}
/* OPMULA a, b / OPMSUB b, a: d = a x b */
static inline void vk_cross(f32 *d, const f32 *a, const f32 *b)
{
    f32 x = a[1] * b[2] - b[1] * a[2];
    f32 y = a[2] * b[0] - b[2] * a[0];
    f32 z = a[0] * b[1] - b[0] * a[1];
    d[0] = x; d[1] = y; d[2] = z;
}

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
s32 track_collide_obb_terrain(const f32 *mat, const f32 *centre, const f32 *half, u8 *out)
{
    u8 *sp_base;
    u8 *world;
    u8 *polys;
    u8 *verts;
    u8 **list;
    u8 **cellp;
    u32 width;
    s32 x0, z0, x1, z1, x, z;
    s32 count;
    s32 i;
    s32 found;
    f32 h_lo, h_hi, prev_lo, prev_hi;
    f32 W[8][4] __attribute__((aligned(16)));   /* VU vf20..vf27: transformed box corners */
    f32 A[3][3];        /* VU vf5..vf7 xyz after 0xAD0: scaled box axes (w never read) */
    const f32 *K;       /* VU vf19 for 0x3B8 = the qword at sp+768: (1, sp+772, 0.001, sp+780) */
    u32 vi1 = 0;        /* VU vi1: 0x3B8 result */

    sp_base = (__typeof__(sp_base))__builtin_stack_address(); __asm__ volatile("" : "+r"(sp_base));   /* opaque $sp: no visible N($sp) for frame_parity */
    list = (u8 **)SPB(352);
    world = *(u8 **)(*(u8 **)(ps2_gp + 0x7CC) + 12);

    /* VU register contract: the original leaves vf8 = row 3 of mat (0013A6D0 reads a stale vf8.w) */
    __asm__ volatile("lqc2 $vf8,0(%0)" : : "r"(mat + 12) : "memory");
    /* 1: VU0 0x848: box corners + AABB (min -> sp+784, max -> sp+800) */
    {
        f32 px = centre[0] + half[0], py = centre[1] + half[1], pz = centre[2] + half[2];
        f32 mx = centre[0] - half[0], my = centre[1] - half[1], mz = centre[2] - half[2];
        f32 lo0, lo1, lo2, hi0, hi1, hi2;
        /* corner k: x = +half when k < 4, y = +half when (k & 2) == 0, z = +half when (k & 1) == 0 */
        for (s32 k = 0; k < 8; k++) {
            f32 x = (k & 4) ? mx : px, y = (k & 2) ? my : py, z = (k & 1) ? mz : pz;
            for (s32 l = 0; l < 4; l++)
                W[k][l] = ((mat[l] * x + mat[4 + l] * y) + mat[8 + l] * z) + mat[12 + l];
        }
        lo0 = vk_mini(W[0][0], W[1][0]); lo1 = vk_mini(W[0][1], W[1][1]); lo2 = vk_mini(W[0][2], W[1][2]);
        hi0 = vk_max(W[0][0], W[1][0]); hi1 = vk_max(W[0][1], W[1][1]); hi2 = vk_max(W[0][2], W[1][2]);
        for (s32 k = 2; k < 8; k++) {
            lo0 = vk_mini(lo0, W[k][0]); lo1 = vk_mini(lo1, W[k][1]); lo2 = vk_mini(lo2, W[k][2]);
            hi0 = vk_max(hi0, W[k][0]); hi1 = vk_max(hi1, W[k][1]); hi2 = vk_max(hi2, W[k][2]);
        }
        *(f32 *)SPB(784) = lo0; *(f32 *)SPB(788) = lo1; *(f32 *)SPB(792) = lo2;
        *(f32 *)SPB(800) = hi0; *(f32 *)SPB(804) = hi1; *(f32 *)SPB(808) = hi2;
        /* Hidden register contract: both callers (0014F3A0, 001573D0) call 0014E240 next, and it takes these 8
           corners in vf20..vf27 (it spills them to its sp+208). C cannot write VU registers, so the corners are
           handed over with lqc2 exactly as microprogram 0x848 leaves them (nothing later in this function
           touches vf20..vf27). */
        __asm__ volatile("lqc2 $vf20,0(%0)\n\tlqc2 $vf21,16(%0)\n\tlqc2 $vf22,32(%0)\n\tlqc2 $vf23,48(%0)\n\t"
                         "lqc2 $vf24,64(%0)\n\tlqc2 $vf25,80(%0)\n\tlqc2 $vf26,96(%0)\n\tlqc2 $vf27,112(%0)"
                         : : "r"(W), "m"(W));
    }

    {
        f32 min_x = *(f32 *)(world + 32);
        f32 min_z = *(f32 *)(world + 40);
        x0 = (s32)(*(f32 *)SPB(784) - min_x);
        z0 = (s32)(*(f32 *)SPB(792) - min_z);
        x1 = (s32)(*(f32 *)SPB(800) - min_x);
        z1 = (s32)(*(f32 *)SPB(808) - min_z);
    }

    /* 2: collect the polygons of the covered grid cells */
    count = 0;
    width = *(u16 *)(world + 16);
    polys = *(u8 **)(world + 76);
    cellp = (u8 **)(world + 80 + ((x0 + (s32)(width * (u32)z0)) << 2));
    for (z = z0; z <= z1; z++) {
        u8 **cell = cellp;
        for (x = x0; x <= x1; x++, cell++) {
            u8 *c = *cell;
            u16 *ids;
            s32 n;
            if (c == NULL) {
                continue;
            }
            n = c[1];
            ids = (u16 *)(c + (u32)c[0] * 2 + 2);
            while (n > 0) {
                u8 *poly = polys + ((u32)*ids << 3);
                u8 flags = poly[7];
                n--;
                ids++;
                if (flags & 0x80) {
                    continue;
                }
                if (count == 64) {
                    goto collected;
                }
                poly[7] = flags | 0x80;
                list[count++] = poly;
            }
        }
        cellp += *(u16 *)(world + 16);
    }
    if (count == 0) {
        return 0;
    }

collected:
    /* 3: vf19 = (1, sp+772, 0.001, sp+780); sp+816 = M * centre; vf18 = half-extents; box axes */
    *(u32 *)SPB(768) = 0x3F800000U;
    *(u32 *)SPB(776) = 0x3A83126FU;
    {   /* vmulax / vmadday / vmaddaz / vmaddw: sp+816 = M * centre (4 lanes) */
        f32 r[4];
        for (s32 l = 0; l < 4; l++)
            r[l] = ((mat[l] * centre[0] + mat[4 + l] * centre[1]) + mat[8 + l] * centre[2]) + mat[12 + l] * centre[3];
        for (s32 l = 0; l < 4; l++)
            ((f32 *)SPB(816))[l] = r[l];
    }
    K = (const f32 *)SPB(768);
    /* VU0 0xAD0: A[k].xyz = M[k].xyz * half[k]; its transpose (vf1..vf3) is folded into vk_axis */
    for (s32 k = 0; k < 3; k++) {
        A[k][0] = mat[4 * k] * half[k];
        A[k][1] = mat[4 * k + 1] * half[k];
        A[k][2] = mat[4 * k + 2] * half[k];
    }

    verts = *(u8 **)(world + 64);
    *(u32 *)SPB(644) = 0;
    *(u32 *)SPB(652) = 0;
    *(u32 *)SPB(672) = 0;
    *(u32 *)SPB(680) = 0;
    found = 0;
    h_lo = 0.0f;
    h_hi = 0.0f;

    /* 4: pipelined separating-axis test over the queued polygons */
    for (i = 0; i <= count; i++) {
        *(u128 *)SPB(608) = *(u128 *)SPB(656);   /* previous slab centre */
        *(u128 *)SPB(624) = *(u128 *)SPB(640);   /* previous slab normal */
        prev_lo = h_lo;
        prev_hi = h_hi;

        if (i < count) {
            u8 *poly = list[i];
            u8 mode;
            const f32 *v0, *v1;
            f32 tx, ty, tz;

            poly[7] &= 0x7F;
            mode = poly[6] & 3;
            if (mode == 0) {
                h_lo = 32.0f;
            } else if (mode == 2) {
                h_lo = 0.03125f * (f32)(s32)(poly[4] + 1);
            } else {
                h_lo = 0.0f;
            }
            mode = poly[6] & 0xC;
            if (mode == 0) {
                h_hi = 32.0f;
            } else if (mode == 8) {
                h_hi = 0.03125f * (f32)(s32)(poly[4] + 1);
            } else {
                h_hi = 0.0f;
            }

            v0 = (const f32 *)(verts + ((u32)*(u16 *)(poly + 0) << 4));
            v1 = (const f32 *)(verts + ((u32)*(u16 *)(poly + 2) << 4));
            tx = *(f32 *)SPB(816);
            ty = *(f32 *)SPB(820);
            tz = *(f32 *)SPB(824);

            *(f32 *)SPB(676) = 0.5f * (h_lo + h_hi);
            *(f32 *)SPB(656) = 0.5f * (v1[0] + v0[0]);
            *(f32 *)SPB(688) = 0.5f * (v1[0] - v0[0]);
            *(f32 *)SPB(660) = 0.5f * (((v1[1] + v0[1]) + h_lo) - h_hi);
            *(f32 *)SPB(692) = 0.5f * (v1[1] - v0[1]);
            *(f32 *)SPB(664) = 0.5f * (v1[2] + v0[2]);
            *(f32 *)SPB(696) = 0.5f * (v1[2] - v0[2]);
            *(f32 *)SPB(640) = v1[2] - v0[2];
            *(f32 *)SPB(648) = v0[0] - v1[0];
            *(f32 *)SPB(704) = *(f32 *)SPB(656) - tx;
            *(f32 *)SPB(708) = *(f32 *)SPB(660) - ty;
            *(f32 *)SPB(712) = *(f32 *)SPB(664) - tz;
            /* transpose of the 3x3 (672 / 688 / 704 rows) into 720 / 736 / 752 */
            *(u32 *)SPB(720) = *(u32 *)SPB(672);
            *(u32 *)SPB(736) = *(u32 *)SPB(676);
            *(u32 *)SPB(752) = *(u32 *)SPB(680);
            *(u32 *)SPB(724) = *(u32 *)SPB(688);
            *(u32 *)SPB(740) = *(u32 *)SPB(692);
            *(u32 *)SPB(756) = *(u32 *)SPB(696);
            *(u32 *)SPB(728) = *(u32 *)SPB(704);
            *(u32 *)SPB(744) = *(u32 *)SPB(708);
            *(u32 *)SPB(760) = *(u32 *)SPB(712);
        }

        if (i != 0) {
            if (vi1 != 0) {
                /* contact normal = normalize(previous slab normal), then corners vs slab (VU0 0xA00) */
                {   /* VU0 vmul/vadd/vrsqrt/vmulq.xyz + vmove.w as C (microprogram 0xa00 reads only vf4, vf14
                       and vf20..vf27, so the vf9..vf11 / Q the asm normaliser left do not matter) */
                    const f32 *A = (const f32 *)SPB(624);
                    f32 n = (A[0] * A[0] + A[1] * A[1]) + A[2] * A[2];
                    f32 q = vu_rsqrt(n);
                    f32 r0 = A[0] * q, r1 = A[1] * q, r2 = A[2] * q, r3 = A[3];
                    f32 *D = (f32 *)(out + 32);
                    D[0] = r0; D[1] = r1; D[2] = r2; D[3] = r3;
                }
                /* vf14 stays as the original's lqc2 leaves it: 00162450 stores a stale vf14.w (001573D0 calls
                   it through 00162670 after this function) */
                __asm__ volatile("lqc2 $vf14,32(%0)" : : "r"(out) : "memory");
                {   /* VU0 0xA00: t_k = (W_k - P) * N (xyz); out+0 / out+16 = per-corner x/z sums */
                    const f32 *P = (const f32 *)SPB(608), *N = (const f32 *)(out + 32);
                    for (s32 k = 0; k < 8; k++) {
                        f32 tx = (W[k][0] - P[0]) * N[0], tz = (W[k][2] - P[2]) * N[2];
                        ((f32 *)out)[k] = tx + tz;   /* the VU adds x + z or z + x per corner: same sum */
                    }
                }
                *(u8 **)(out + 48) = list[i - 1];
                *(f32 *)(out + 52) = prev_lo;
                *(f32 *)(out + 56) = prev_hi;
                out += 64;
                found++;
                if (found == 8) {
                    return 8;
                }
            }
        }

        if (i < count) {
            __asm__ volatile("lqc2 $vf14,0(%0)" : : "r"(SPB(640)) : "memory");   /* same contract */
            /* VU0 0x3B8: separating-axis test, vi1 = 0 at the first separating axis, else 1 */
            const f32 *n = (const f32 *)SPB(640), *e12 = (const f32 *)SPB(672), *e13 = (const f32 *)SPB(688);
            const f32 *r9 = (const f32 *)SPB(720), *r10 = (const f32 *)SPB(736), *r11 = (const f32 *)SPB(752);
            f32 ax[3];
            vi1 = 0;
            if (vk_axis(n, r9, r10, r11, (const f32 (*)[3])A, K)) goto sat_done;
            if (vk_axis(A[0], r9, r10, r11, (const f32 (*)[3])A, K)) goto sat_done;
            if (vk_axis(A[1], r9, r10, r11, (const f32 (*)[3])A, K)) goto sat_done;
            if (vk_axis(A[2], r9, r10, r11, (const f32 (*)[3])A, K)) goto sat_done;
            for (s32 k = 0; k < 3; k++) {
                vk_cross(ax, e12, A[k]);
                if (vk_axis(ax, r9, r10, r11, (const f32 (*)[3])A, K)) goto sat_done;
            }
            for (s32 k = 0; k < 3; k++) {
                vk_cross(ax, e13, A[k]);
                if (vk_axis(ax, r9, r10, r11, (const f32 (*)[3])A, K)) goto sat_done;
            }
            vi1 = 1;
        sat_done:;
        }
    }
    return found;
}
