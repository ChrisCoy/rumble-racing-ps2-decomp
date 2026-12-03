#ifndef PS2TYPES_H
#define PS2TYPES_H
/* Common types for readable PS2 (R5900) translations. 32-bit pointers on target. */
typedef unsigned char      u8;
typedef signed char        s8;
typedef unsigned short     u16;
typedef short              s16;
typedef unsigned int       u32;
typedef int                s32;
typedef unsigned long long u64;
typedef long long          s64;
typedef float              f32;
typedef double             f64;
typedef u32                uintptr_t;
typedef s32                intptr_t;
typedef u32                size_t;
typedef s32                ssize_t;
typedef s32                bool;
#define true  1
#define false 0
/* Always a 2 x u64 vector (existing code subscripts u128 values).
 * NOTE: the original R5900 code passes a u128 argument in ONE 128-bit GPR, but GCC's EABI passes this type BY
 * REFERENCE (a pointer in the next int register). Declare game parameters that only use the low 64 bits as u64. */
typedef u64 __attribute__((__vector_size__(16), aligned(16))) u128;
typedef s64 __attribute__((__vector_size__(16), aligned(16))) s128;
typedef __builtin_va_list  va_list;
#define va_start(ap, param) __builtin_va_start(ap, param)
#define va_end(ap)          __builtin_va_end(ap)
#define va_arg(ap, type)    __builtin_va_arg(ap, type)
#define NULL ((void *)0)

static inline f32 ps2_sqrtf(f32 x) {
    f32 r;
    __asm__("sqrt.s %0, %1" : "=f"(r) : "f"(x));
    return r;
}
#define sqrtf(x)            ps2_sqrtf(x)
#define __builtin_sqrtf(x)  ps2_sqrtf(x)
#define sqrt(x)             ps2_sqrtf((f32)(x))
#define SQRT(x)             ps2_sqrtf((f32)(x))

static inline f32 ps2_fabsf(f32 x) {
    f32 r;
    __asm__("abs.s %0, %1" : "=f"(r) : "f"(x));
    return r;
}
#define fabsf(x)            ps2_fabsf(x)
#define __builtin_fabsf(x)  ps2_fabsf(x)
#define fabs(x)             ps2_fabsf((f32)(x))
#define ABS(x)              ((x) < 0 ? -(x) : (x))
#define __builtin_mips_mfc0(reg, sel) ({ u32 _r; __asm__ volatile("mfc0 %0, $" #reg : "=r"(_r)); _r; })

static inline u32 ps2_plzcw(s32 x) {
    u32 u = (u32)(x < 0 ? ~x : x);
    return u ? (u32)(__builtin_clz(u) - 1) : 31U;
}

/* Bit-exact pure-C equivalent of PS2 COP1 `rsqrt.s fd, num, x` and VU0 `vrsqrt Q, num, x`
 * (round-toward-zero num / sqrt(|x|)). R5900 COP1 sqrt.s & div.s round-to-nearest while
 * COP1 rsqrt.s and VU0 vrsqrt round-toward-zero; exact 24x24->48-bit mantissa checks
 * correct any +1 ULP RN rounding in both steps. */
static inline f32 ps2_rsqrt_div_rz(f32 num, f32 x) {
    union { f32 f; u32 u; } nv, cv, dv, qv;
    u32 u, nu, sign, ex, mx, en, mn, ed, md, eq, mq;
    s32 sh, sh2;
    nv.f = num;
    cv.f = x;
    sign = nv.u & 0x80000000U;
    nu = nv.u & 0x7FFFFFFFU;
    u = cv.u & 0x7FFFFFFFU;
    if ((u & 0x7F800000U) == 0U) {
        qv.u = sign | 0x7F7FFFFFU;
        return qv.f;
    }
    if ((nu & 0x7F800000U) == 0U) {
        qv.u = sign;
        return qv.f;
    }
    cv.u = u;
    dv.f = ps2_sqrtf(cv.f);
    ex = (u >> 23) & 0xFFU;
    mx = 0x800000U | (u & 0x7FFFFFU);
    ed = (dv.u >> 23) & 0xFFU;
    md = 0x800000U | (dv.u & 0x7FFFFFU);
    sh = (s32)ex - 2 * (s32)ed + 150;
    if (sh < 0 || ((u64)md * (u64)md > ((u64)mx << sh))) {
        dv.u -= 1U;
    }
    nv.u = nu;
    qv.f = nv.f / dv.f;
    if ((qv.u & 0x7F800000U) == 0U) {
        qv.u = sign;
        return qv.f;
    }
    en = (nu >> 23) & 0xFFU;
    mn = 0x800000U | (nu & 0x7FFFFFU);
    ed = (dv.u >> 23) & 0xFFU;
    md = 0x800000U | (dv.u & 0x7FFFFFU);
    eq = (qv.u >> 23) & 0xFFU;
    mq = 0x800000U | (qv.u & 0x7FFFFFU);
    sh2 = (s32)en + 150 - (s32)eq - (s32)ed;
    if (sh2 < 0 || ((u64)mq * (u64)md > ((u64)mn << sh2))) {
        qv.u -= 1U;
    }
    qv.u |= sign;
    return qv.f;
}

static inline f32 ps2_rsqrtf_rz(f32 x) {
    return ps2_rsqrt_div_rz(1.0f, x);
}

static inline void ps2_vadd4(f32 *dst, const f32 *a, const f32 *b) {
    s32 i;
    for (i = 0; i < 4; i++) dst[i] = a[i] + b[i];
}

static inline void ps2_vmul_mat3x4_v4(f32 *dst, const f32 *mat, const f32 *v) {
    f32 x = v[0], y = v[1], z = v[2];
    s32 i;
    for (i = 0; i < 4; i++) dst[i] = mat[i] * x + mat[4 + i] * y + mat[8 + i] * z;
}

static inline void ps2_vmul_mat4x4_v4(f32 *dst, const f32 *mat, const f32 *v) {
    f32 x = v[0], y = v[1], z = v[2], w = v[3];
    s32 i;
    for (i = 0; i < 4; i++) dst[i] = mat[i] * x + mat[4 + i] * y + mat[8 + i] * z + mat[12 + i] * w;
}

/* Bit-exact pure-C equivalent of VU0 `vcallms 0x000`: dst = matB * matA (column-major 4x4).
 * Uses a temporary buffer so dst may alias matA or matB safely. */
static inline void ps2_vmul_mat4x4(f32 *dst, const f32 *matB, const f32 *matA) {
    f32 tmp[16];
    s32 c;
    for (c = 0; c < 4; c++) {
        ps2_vmul_mat4x4_v4(tmp + c * 4, matB, matA + c * 4);
    }
    for (c = 0; c < 16; c++) {
        dst[c] = tmp[c];
    }
}

/* VU0 vcallms 0x318: 4x4 rigid-body inverse (transpose 3x3 + -t * R^T, w = (src.w, 1)) */
static inline void ps2_vinv_mat4x4(f32 *dst, const f32 *src) {
    f32 out[16];
    f32 nx = 0.0f - src[12];
    f32 ny = 0.0f - src[13];
    f32 nz = 0.0f - src[14];
    out[0]  = src[0]; out[1]  = src[4]; out[2]  = src[8];  out[3]  = src[3];
    out[4]  = src[1]; out[5]  = src[5]; out[6]  = src[9];  out[7]  = src[7];
    out[8]  = src[2]; out[9]  = src[6]; out[10] = src[10]; out[11] = src[11];
    out[12] = out[0] * nx + out[4] * ny + out[8]  * nz;
    out[13] = out[1] * nx + out[5] * ny + out[9]  * nz;
    out[14] = out[2] * nx + out[6] * ny + out[10] * nz;
    out[15] = 1.0f;
    for (int i = 0; i < 16; i++) dst[i] = out[i];
}

static inline void ps2_vcross_norm(f32 *dst, const f32 *a, const f32 *b) {
    f32 cx = a[1] * b[2] - a[2] * b[1];
    f32 cy = a[2] * b[0] - a[0] * b[2];
    f32 cz = a[0] * b[1] - a[1] * b[0];
    f32 lsq = cx * cx + cy * cy + cz * cz;
    f32 inv = (lsq > 0.0f) ? ps2_rsqrt_div_rz(1.0f, lsq) : 0.0f;
    dst[0] = cx * inv;
    dst[1] = cy * inv;
    dst[2] = cz * inv;
    dst[3] = 0.0f;
}

/* Naming convention (symbols are auto-resolved to their real addresses at link time):
 *   func_XXXXXXXX  -> function at address 0xXXXXXXXX    e.g. extern s32 func_00123450(s32 a);
 *   D_XXXXXXXX     -> global data at 0xXXXXXXXX         e.g. extern u32 D_00456780;
 */

/* The game keeps small data/bss near $gp (game _gp = 0x1F16F0).  Metrowerks emitted
 * `lw/sw ..., off($gp)` for those slots; accessing them through this register variable
 * reproduces the original gp-relative instructions exactly (real address = 0x1F16F0 + off).
 * Use these instead of `extern D_...` whenever the disassembly says ($gp). */
#ifdef PS2_FULL_BUILD
/* Full build / difftest: C code never uses $gp (-G0), and the game's GP base is fixed at 0x001F16F0. */
#define ps2_gp ((u32)0x001F16F0)
#else
/* Single function linked at its original address: read the live $gp (64-bit GPR, truncated). */
register u64 ps2_gp_r asm("$28");
#define ps2_gp ((u32)ps2_gp_r)
#endif
#define GP8(off)    (*(volatile u8  *)(ps2_gp + (off)))
#define GP16(off)   (*(volatile u16 *)(ps2_gp + (off)))
#define GP32(off)   (*(volatile u32 *)(ps2_gp + (off)))
#define GPF32(off)  (*(volatile f32 *)(ps2_gp + (off)))

/* 64-bit GPRs: volatile u64 accesses are single native ld/sd (atomic for GS/IPU MMIO). */
static inline void ps2_sd64(u32 addr, u64 val) { *(volatile u64 *)addr = val; }
static inline u64 ps2_ld64(u32 addr) { return *(volatile u64 *)addr; }
/* One 128-bit transfer (lq + sq through $t0). GCC splits every u128 access into two 64-bit ld/sd, which pops a
 * hardware FIFO (VIF0/VIF1/GIF/IPU at 0x10004000..0x10007000) twice. Both addresses must be 16-byte aligned. */
static inline void ps2_copy_qword(u32 dst, u32 src) {
    __asm__ volatile("lq $8, 0(%1)\n\tsq $8, 0(%0)" : : "r"(dst), "r"(src) : "$8", "memory");
}

/* R5900 COP0 / interrupt / barrier hardware primitives */
static inline u32 ps2_mfc0_count(void) {
    u32 v;
    __asm__ volatile("mfc0 %0, $9" : "=r"(v));
    return v;
}
static inline u32 ps2_mfc0_status(void) {
    u32 v;
    __asm__ volatile("mfc0 %0, $12" : "=r"(v));
    return v;
}
static inline void ps2_di(void) {
    u32 status;
    __asm__ volatile(
        ".set push\n\t.set noreorder\n"
        "lui $1, 1\n"
        "1:\n\t"
        ".word 0x42000039\n\t" /* di */
        ".word 0x0000040f\n\t" /* sync.p */
        "mfc0 %0, $12\n\t"
        "and %0, %0, $1\n\t"
        "bnez %0, 1b\n\t"
        "nop\n\t"
        ".set pop"
        : "=&r"(status) : : "$1", "memory");
}
static inline void ps2_ei(void) {
    __asm__ volatile(".word 0x42000038" ::: "memory"); /* ei */
}
static inline void ps2_sync_l(void) {
    __asm__ volatile(".word 0x0000000f" ::: "memory"); /* sync.l */
}
static inline void ps2_sync_p(void) {
    __asm__ volatile(".word 0x0000040f" ::: "memory"); /* sync.p */
}
static inline u32 ps2_cfc2_vi28(void) {
    u32 v;
    __asm__ volatile("cfc2 %0, $28" : "=r"(v));
    return v;
}
static inline void ps2_ctc2_vi28(u32 v) {
    __asm__ volatile("ctc2 %0, $28" : : "r"(v));
}
/* Calls func_00156830(u128 $a0, u32 $a1): if qptr != NULL loads 128-bit qword into $a0, else zeroes $a0. */
static inline void ps2_call_00156830(const void *qptr, u32 mode) {
    extern void func_00156830(void);
    register u32 r_mode __asm__("$5") = mode;
    if (qptr != NULL) {
        __asm__ volatile(
            "lq $4, 0(%0)\n\t"
            "jal func_00156830\n\t"
            "nop"
            : "+r"(qptr), "+r"(r_mode)
            :
            : "$1", "$2", "$3", "$4", "$6", "$7", "$8", "$9", "$10", "$11", "$12", "$13",
              "$14", "$15", "$24", "$25", "$31", "hi", "lo", "memory");
    } else {
        __asm__ volatile(
            "por $4, $0, $0\n\t"
            "jal func_00156830\n\t"
            "nop"
            : "+r"(r_mode)
            :
            : "$1", "$2", "$3", "$4", "$6", "$7", "$8", "$9", "$10", "$11", "$12", "$13",
              "$14", "$15", "$24", "$25", "$31", "hi", "lo", "memory");
    }
}
#endif
