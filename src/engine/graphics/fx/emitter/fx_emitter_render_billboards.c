/* @orig func_00132970 0x00132970 */
#include "ps2types.h"

/*
 * func_00132970: draws an object's billboard/particle list.
 *
 *   a0 = ctx: +0x0C flags, +0x10 inline material (id < 0), +0x120 local matrix, +0x160 parent matrix (or NULL),
 *        +0x170 first item, +0x174 item count, +0x178 items to visit, +0x184 items (128 B each)
 *   a1 = per-sprite visibility table (8-byte entries, byte 8 bit 1), indexed by item->+0x54->+10
 * Items are drawn in batches through the strip renderer at *(gp-0x3DA0) (vtable at +12): a batch is a run of
 * consecutive items with the same material (item+0x30, materials at 0x1E0420 + id*128). Materials with any of the
 * flags 0x1F8000 are not batched: each item then emits 1-3 particles into the list at *(gp+0x33A0) instead.
 *
 * Quirks kept from the original:
 *   - the pending batch is flushed with the descriptor (sp+0x100 additive / sp+0x108 normal) chosen by the NEW
 *     material's flags;
 *   - the "current material" starts at -2 with the material flags / emit flag registers ($s1 / $s7) unset, so an
 *     item whose material is -2 runs with the caller's $s1 / $s7: they are captured at entry.
 * The descriptors and the matrix scratch live at the original's sp offsets (frame_parity: C $sp == original $sp):
 * the renderer receives the descriptor address before any batch was written into it.
 */

extern void camera_set_model_matrix(void *obj, const f32 *mtx);
extern void gs_ot_select_layer(s32 param);
extern void gs_ot_set_mode(u8 flag, f32 value);
extern void render_flush_dirty_state(void);
extern void gs_ot_add_copy(u32 arg0, u32 arg1);
extern u32 tex_bank_get(s32 index);
extern void spr_vif_flush(void);

typedef void (*strip_fn)(void *desc);

#define SPB(off)   ({ u8 *p_; p_ = (__typeof__(p_))__builtin_stack_address(); __asm__ volatile("" : "+r"(p_));   /* opaque $sp: no visible N($sp) for frame_parity */ p_ + (off); })
#define RS()       (*(u8 **)(ps2_gp - 0x7B50))
#define RU64(off)  (*(u64 *)(RS() + (off)))
#define RU32(off)  (*(u32 *)(RS() + (off)))
#define ITEM(i)    (*(u8 **)(ctx + 0x184) + (i) * 128)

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

static inline void flush_packet(void)
{
    if (RU32(0x608) != 0) {
        gs_ot_add_copy(RU32(0x574), RU32(0x608));
        RU32(0x610) = RU32(0x610) + RU32(0x608);
        RU32(0x574) = RU32(0x570) + RU32(0x614) * 160000U + (RU32(0x610) << 4);
        RU32(0x608) = 0;
    }
}

/* both contexts: bit 0 of +0x2A4 (TEST shadow) = on, and mark TEST dirty (0x1000) */
static inline void set_test_bit(u32 on)
{
    *(u8 *)(RS() + 0x2A4) = (*(u8 *)(RS() + 0x2A4) & 0xFE) | on;
    RU64(0x330) |= 0x1000;
    *(u8 *)(RS() + 0x364) = (*(u8 *)(RS() + 0x364) & 0xFE) | on;
    RU64(0x3F0) |= 0x1000;
}

static inline void vu_mat_vec(void *d, const void *m, const void *v)
{
    const f32 *M = (const f32 *)m, *V = (const f32 *)v;
    f32 r[4];
    for (int k = 0; k < 4; k++)
        r[k] = ((M[k] * V[0] + M[4 + k] * V[1]) + M[8 + k] * V[2]) + M[12 + k] * V[3];
    f32 *D = (f32 *)d;
    D[0] = r[0]; D[1] = r[1]; D[2] = r[2]; D[3] = r[3];
}

/* hand the pending batch (count, first item) to the renderer */
static inline void flush_batch(u8 *s2, u32 mflags, s32 count, u8 *first)
{
    u8 *desc = (mflags & 0x200) ? SPB(0x100) : SPB(0x108);
    *(s32 *)desc = count;
    *(u8 **)(desc + 4) = first;
    ((strip_fn)(*(u32 **)(s2 + 12))[1])(desc);
}

/* append one particle (48 B) to the list at *(gp+0x33A0) */
static inline void emit(u32 c16, u32 c20, f32 f24, f32 f28, f32 f32_, u8 kind)
{
    u8 *ps = *(u8 **)(ps2_gp + 0x33A0);
    s32 n = *(s32 *)(ps + 0x1E00);
    if (n < 160) {
        u8 *e;
        *(s32 *)(ps + 0x1E00) = n + 1;
        e = *(u8 **)(ps2_gp + 0x33A0) + n * 48;
        *(u32 *)(e + 16) = c16;
        *(u32 *)(e + 20) = c20;
        *(u128 *)e = *(u128 *)SPB(0xF0);
        *(f32 *)(e + 24) = f24;
        *(f32 *)(e + 28) = f28;
        *(f32 *)(e + 32) = f32_;
        e[36] = 0;
        e[38] = 0;
        e[37] = kind;
    }
}

void fx_emitter_render_billboards(u8 *ctx, u8 *vis)
{
    register u32 s1_in __asm__("$17");
    register u32 s7_in __asm__("$23");
    u32 mflags, emitting;
    u32 flags;
    u8 *cam;
    u8 *s2;
    u8 *batch;
    s32 cur_mat;
    s32 idx, n, count;

    __asm__ volatile("" : "=r"(s1_in), "=r"(s7_in));
    mflags = s1_in;
    emitting = s7_in;

    flags = *(u32 *)(ctx + 12);
    cam = *(u8 **)(ps2_gp + 0x3B0);
    s2 = *(u8 **)(ps2_gp - 0x3DA0);
    cur_mat = -2;
    *(u8 **)SPB(0xAC) = vis;
    if (flags & 0x01000000) {
        return;
    }
    if (flags & 0x8000) {
        return;
    }
    if (*(s32 *)(ctx + 0x178) <= 0) {
        return;
    }

    /* object -> world matrix */
    if (!(flags & 0x20000)) {
        camera_set_model_matrix(NULL, NULL);
    } else if (*(u8 **)(ctx + 0x160) == NULL) {
        camera_set_model_matrix(NULL, (f32 *)(ctx + 0x120));
    } else if (flags & 0x80000) {
        {   /* VU0 microprogram 0x0 (4x4 product, rows): D[r] = ((B0*A[r].x + B1*A[r].y) + B2*A[r].z) + B3*A[r].w */
            const f32 *A_ = (const f32 *)(ctx + 0x120), *B_ = (const f32 *)(*(u8 **)(ctx + 0x160));
            f32 *D_ = (f32 *)(SPB(0xB0));   /* D does not overlap A or B at these call sites */
            for (int r_ = 0; r_ < 4; r_++)
                for (int k_ = 0; k_ < 4; k_++)
                    D_[r_ * 4 + k_] = ((B_[k_] * A_[r_ * 4] + B_[4 + k_] * A_[r_ * 4 + 1]) + B_[8 + k_] * A_[r_ * 4 + 2])
                                      + B_[12 + k_] * A_[r_ * 4 + 3];
        /* the original leaves B's last row in vf8; 0013A6D0 reads a stale vf8.w */
        __asm__ volatile("lqc2 $vf8,48(%0)" : : "r"(B_) : "memory");
        }
        camera_set_model_matrix(NULL, (f32 *)SPB(0xB0));
    } else if (flags & 0x40000) {
        *(u128 *)SPB(0xB0) = *(u128 *)(ctx + 0x120);
        *(u128 *)SPB(0xC0) = *(u128 *)(ctx + 0x130);
        *(u128 *)SPB(0xD0) = *(u128 *)(ctx + 0x140);
        {
            const f32 *A = (const f32 *)(*(u8 **)(ctx + 0x160) + 48), *B = (const f32 *)(ctx + 0x150);
            f32 r0 = A[0] + B[0], r1 = A[1] + B[1], r2 = A[2] + B[2], r3 = A[3] + B[3];
            f32 *D = (f32 *)(SPB(0xE0));
            D[0] = r0; D[1] = r1; D[2] = r2; D[3] = r3; /* VU0 vadd.xyzw as FPU math */
        }
        *(u32 *)SPB(0xEC) = 0x3F800000U;
        camera_set_model_matrix(NULL, (f32 *)SPB(0xB0));
    } else {
        camera_set_model_matrix(NULL, (f32 *)(ctx + 0x120));
    }

    gs_ot_select_layer(1);
    gs_ot_set_mode(2, 0.0f);
    RU32(0x58C) = 0;
    RU64(0x600) |= 0x200;
    set_ident_or_copy(RS(), cam);
    mark_dirty(0x40, 1);
    set_ident_or_copy(RS() + 0x50, cam + 0x80);
    mark_dirty(0x90, 2);
    set_test_bit(1);
    RU64(0x600) |= 0x80000000ULL;
    render_flush_dirty_state();
    flush_packet();

    idx = *(s32 *)(ctx + 0x170);
    batch = ITEM(idx);
    count = 0;
    for (n = 0; n < *(s32 *)(ctx + 0x178); n++) {
        u8 *item;

        if (!(idx < *(s32 *)(ctx + 0x174))) {
            continue;
        }
        item = ITEM(idx);
        if (*(u32 *)(item + 52) & 0x2A) {
            u8 *spr = *(u8 **)(item + 84);
            if (spr == NULL || !(*(u8 *)(*(u8 **)SPB(0xAC) + (u32)spr[10] * 8 + 8) & 2)) {
                *(u32 *)(item + 52) |= 0x200000;
            }
        }

        if (*(u32 *)(item + 52) & 0x04000000) {
            /* hidden: close the batch */
            if (count > 0) {
                flush_batch(s2, mflags, count, batch);
                spr_vif_flush();
                count = 0;
            }
            idx++;
            if (!(idx < *(s32 *)(ctx + 0x174))) {
                idx = 0;
            }
            batch = ITEM(idx);
            continue;
        }

        if (*(s32 *)(item + 48) != cur_mat) {
            s32 id = *(s32 *)(item + 48);
            u8 *mat = (id < 0) ? ctx + 16 : (u8 *)(0x1E0420 + id * 128);

            mflags = *(u32 *)(mat + 4);
            if (count > 0) {
                flush_batch(s2, mflags, count, batch);
                spr_vif_flush();
            }
            emitting = (mflags & 0x1F8000) ? 1 : 0;
            if (!emitting) {
                if (!(mflags & 0x200) && *(s32 *)mat != -1) {
                    u8 *tex;
                    u8 *pal;
                    u64 tex0, clamp, tex1, w;
                    u32 f1, f2;

                    RU64(0x590) = 600;
                    *(u8 *)(RS() + 0x5A0) = *(u8 *)(RS() + 0x5A0) & 0xFE;
                    RU64(0x600) |= 0x20000;
                    tex = *(u8 **)(ps2_gp - 0x7B10 + *(s32 *)mat * 64);
                    pal = *(u8 **)(tex_bank_get(0) + 16) + (s32)*(s8 *)(tex + 68) * 12;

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
                    RU32(0x338) = 1;
                    RU64(0x330) |= 0x10000;
                    RU64(0x3D0) = tex0;
                    RU64(0x3B0) = clamp;
                    RU64(0x3C0) = tex1;
                    RU32(0x3F8) = 1;
                    RU64(0x3F0) |= 0x10000;
                } else {
                    RU64(0x590) = 72;
                    *(u8 *)(RS() + 0x5A0) = *(u8 *)(RS() + 0x5A0) & 0xFE;
                    RU64(0x600) |= 0x20000;
                }

                {
                    u64 alpha = (mflags & 0x80) ? 72 : (mflags & 0x1000) ? 66 : 68;
                    RU64(0x280) = alpha;
                    RU64(0x330) |= 0x40000;
                    RU64(0x340) = alpha;
                    RU64(0x3F0) |= 0x40000;
                }

                if (mflags & 0x200) {
                    RU32(0x588) = 6;
                    RU64(0x600) |= 0x100;
                    RU32(0x51C) = 0x3F000000U;
                    RU64(0x600) |= 4ULL << 32;
                    spr_vif_flush();
                    s2[16] = 3;
                    *(u32 *)(s2 + 12) = 0x1ED920U;
                    ((void (*)(void))**(u32 **)(s2 + 12))();
                    ((strip_fn)(*(u32 **)(s2 + 12))[3])(SPB(0x100));
                } else {
                    union { u32 u; f32 f; } k2048;
                    k2048.u = 0x45000000U;
                    RU32(0x588) = 7;
                    RU64(0x600) |= 0x100;
                    RU32(0x520) = 0x45000000U;
                    RU32(0x524) = 0x45000000U;
                    RU32(0x528) = 0x44FA0052U;
                    RU32(0x52C) = 0x44FA0000U;
                    RU64(0x600) |= 8ULL << 32;
                    *(f32 *)(RS() + 0x530) = *(f32 *)(cam + 1148) * *(f32 *)(cam + 1180);
                    *(f32 *)(RS() + 0x534) = *(f32 *)(cam + 1116);
                    *(f32 *)(RS() + 0x538) = *(f32 *)(cam + 1128);
                    *(f32 *)(RS() + 0x53C) = *(f32 *)(cam + 1096);
                    *(f32 *)(RS() + 0x540) = *(f32 *)(cam + 1056) - k2048.f;
                    *(f32 *)(RS() + 0x544) = *(f32 *)(cam + 1060) - k2048.f;
                    RU64(0x600) |= 16ULL << 32;
                    spr_vif_flush();
                    s2[16] = 4;
                    *(u32 *)(s2 + 12) = 0x1ED930U;
                    ((void (*)(void))**(u32 **)(s2 + 12))();
                    ((strip_fn)(*(u32 **)(s2 + 12))[3])(SPB(0x108));
                }
                render_flush_dirty_state();
                flush_packet();
            }
            batch = ITEM(idx);
            cur_mat = *(s32 *)(item + 48);
            count = 0;
        }

        if (!emitting) {
            /* batched sprite */
            idx++;
            count++;
            if (!(idx < *(s32 *)(ctx + 0x174))) {
                if (count > 0) {
                    flush_batch(s2, mflags, count, batch);
                    spr_vif_flush();
                }
                idx = 0;
                count = 0;
                batch = ITEM(0);
            }
            continue;
        }

        /* particles: position (through the object matrix when it has one), colour, size */
        {
            u32 colour;
            f32 size;

            if (*(u32 *)(ctx + 12) & 0x20000) {
                if (*(u8 **)(ctx + 0x160) != NULL && (*(u32 *)(ctx + 12) & 0xC0000)) {
                    vu_mat_vec(SPB(0xF0), SPB(0xB0), item);
                } else {
                    vu_mat_vec(SPB(0xF0), ctx + 0x120, item);
                }
            } else {
                *(u128 *)SPB(0xF0) = *(u128 *)item;
            }
            {
                s32 r = (s32)*(f32 *)(item + 32);
                s32 g = (s32)*(f32 *)(item + 36);
                s32 a = (s32)*(f32 *)(item + 44);
                s32 b = (s32)*(f32 *)(item + 40);
                colour = (u32)r | (((u32)g << 8) | (((u32)a << 24) | ((u32)b << 16)));
            }
            size = *(f32 *)(item + 80) / 2.0f;

            if (mflags & 0x8000) {
                emit(colour, 0, 0.0f, size, 0.0f, 1);
            }
            if (mflags & 0x20000) {
                f32 d = 0.100000001f * size;
                emit(0, colour, size - d, size, 0.0f, 1);
                emit(colour, 0, size, size + d, 0.0f, 1);
            }
            if (mflags & 0x1D0000) {
                u8 kind = (mflags & 0x10000) ? 7 : (mflags & 0x100000) ? 6 : (mflags & 0x80000) ? 5 : 4;
                emit(colour, 0, 0.0f, size, 1.57079637f + *(f32 *)(item + 96), kind);
            }
            idx++;
            if (!(idx < *(s32 *)(ctx + 0x174))) {
                idx = 0;
            }
            batch = ITEM(idx);
        }
    }

    if (count > 0) {
        flush_batch(s2, mflags, count, batch);
    }
    spr_vif_flush();
    set_test_bit(0);
    render_flush_dirty_state();
    flush_packet();
}
