/* @orig func_001733A0 0x001733A0 */
#include "ps2types.h"

/*
 * func_001733A0 (0x001733A0)
 *
 * Processes and renders a batch of vertex/particle data from a linked list into
 * local vertex position and color buffers, configures graphics state registers
 * in global context D_001E9BA0, and dispatches rendering via interface callbacks.
 */

/* External functions */
extern void gs_ot_select_layer(s32);
extern void gs_ot_set_mode(u8, f32);
extern void gs_ot_add_copy(u32, s32);
extern void render_load_matrix_block(void *);
extern void render_flush_dirty_state(void);
extern void *fx_tex_get_handle(s32);
extern void camera_set_model_matrix(void *obj, void *mtx); /* orig passes $a0 = 0 on both paths */
extern void camera_update_frustum_planes(void *, u32);
extern u32 tex_bank_get(s32 index);
extern void spr_vif_flush(void);

/* External globals */
extern void *g_camera;
extern void *D_001ED950;
extern u8 * volatile g_render_state;
extern void *D_001ED940;
#define PTR_FUN_001ED940 D_001ED940

typedef struct ParticleNode {
    struct ParticleNode *next; /* 0x00 */
    u8 pad04[0xc];             /* 0x04 */
    f32 pos[4];                /* 0x10 */
    f32 size;                  /* 0x20 */
    u8 pad24[8];               /* 0x24 */
    f32 color[3];              /* 0x2c */
    u32 flags;                 /* 0x38 */
} ParticleNode;
_Static_assert(__builtin_offsetof(ParticleNode, size) == 0x20, "size");
_Static_assert(__builtin_offsetof(ParticleNode, color) == 0x2c, "color");
_Static_assert(__builtin_offsetof(ParticleNode, flags) == 0x38, "flags");

typedef struct ParticleSystem {
    u8 pad00[8];               /* 0x00 */
    ParticleNode *nodeList;    /* 0x08 */
    u8 pad0c[4];               /* 0x0c */
    f32 initSize;              /* 0x10 */
    u8 pad14[8];               /* 0x14 */
    f32 r;                     /* 0x1c */
    u8 pad20[8];               /* 0x20 */
    f32 g;                     /* 0x28 */
    u8 pad2c[8];               /* 0x2c */
    f32 b;                     /* 0x34 */
    u8 pad38[0x2c];            /* 0x38 */
    f32 alpha;                 /* 0x64 */
    u32 flags;                 /* 0x68 */
    u8 pad6c[0x24];            /* 0x6c */
    f32 origin[4];             /* 0x90 */
    f32 *transformMatrix;      /* 0xa0 */
} ParticleSystem;
_Static_assert(__builtin_offsetof(ParticleSystem, initSize) == 0x10, "initSize");
_Static_assert(__builtin_offsetof(ParticleSystem, r) == 0x1c, "r");
_Static_assert(__builtin_offsetof(ParticleSystem, g) == 0x28, "g");
_Static_assert(__builtin_offsetof(ParticleSystem, b) == 0x34, "b");
_Static_assert(__builtin_offsetof(ParticleSystem, alpha) == 0x64, "alpha");
_Static_assert(__builtin_offsetof(ParticleSystem, flags) == 0x68, "flags");
_Static_assert(__builtin_offsetof(ParticleSystem, origin) == 0x90, "origin");
_Static_assert(__builtin_offsetof(ParticleSystem, transformMatrix) == 0xa0, "transformMatrix");

typedef struct RenderBatch {
    s32 count;
    s32 pad;
    f32 *positions;
    f32 *colors;
} RenderBatch;

static inline void vu0_mat4_mul_vec_1733A0(void *out, const void *mat, const void *vec) {
    ps2_vmul_mat4x4_v4((f32 *)out, (const f32 *)mat, (const f32 *)vec);
}

/* The original uses only s0..s5 and no callee-saved FPRs: keep GCC off the rest (callees spill them). */
register u32 __res_s6 __asm__("$22");
register u32 __res_s7 __asm__("$23");
register u32 __res_s8 __asm__("$30");
register f32 __res_f20 __asm__("$f20");
register f32 __res_f21 __asm__("$f21");
register f32 __res_f22 __asm__("$f22");
register f32 __res_f23 __asm__("$f23");
register f32 __res_f24 __asm__("$f24");
register f32 __res_f25 __asm__("$f25");
register f32 __res_f26 __asm__("$f26");
register f32 __res_f27 __asm__("$f27");
register f32 __res_f28 __asm__("$f28");
register f32 __res_f29 __asm__("$f29");
register f32 __res_f30 __asm__("$f30");
register f32 __res_f31 __asm__("$f31");

void fx_spark_emitter_render(ParticleSystem *ps) {
    ParticleNode *node;
    void *cam;
    void *rendObj;
    u8 *ctx;
    u8 *res20;
    u8 *res21;
    void **cbTable;
    u64 packedVal1;
    u64 packedVal2;
    u64 packedVal3;
    /* The original's buffers sit at fixed slots of its 3344-byte frame (transVec sp+112, batch sp+128, colours
       sp+144, positions sp+1744) and the renderer callbacks read them (beyond count: stale). This C frame holds
       only register saves (< 112 bytes) and frame_parity grows it to 3344 at the top: build them in place. */
    f32 *posBuf, *colBuf, *transVec;
    RenderBatch *batchp;
#define batch (*batchp)
    f32 alphaVal;
    u32 alphaInt;
    s32 count;

    { u8 *sb_ = (u8 *)__builtin_stack_address(); __asm__ volatile("" : "+r"(sb_)); transVec = (__typeof__(transVec))(sb_ + 112); }   /* opaque $sp + 112 */
    { u8 *sb_ = (u8 *)__builtin_stack_address(); __asm__ volatile("" : "+r"(sb_)); batchp = (__typeof__(batchp))(sb_ + 128); }   /* opaque $sp + 128 */
    { u8 *sb_ = (u8 *)__builtin_stack_address(); __asm__ volatile("" : "+r"(sb_)); colBuf = (__typeof__(colBuf))(sb_ + 144); }   /* opaque $sp + 144 */
    { u8 *sb_ = (u8 *)__builtin_stack_address(); __asm__ volatile("" : "+r"(sb_)); posBuf = (__typeof__(posBuf))(sb_ + 1744); }   /* opaque $sp + 1744 */
    node = ps->nodeList;
    cam = g_camera;
    rendObj = D_001ED950;
    if (node == NULL) {
        return;
    }

    gs_ot_select_layer(1);
    gs_ot_set_mode(2, 0.0f);

    ctx = g_render_state;
    *(u64 *)(ctx + 0x590) = 0x258;
    *(u8 *)(ctx + 0x5a0) &= 0xfe;
    *(u64 *)(ctx + 0x600) |= 0x20000;

    res20 = (u8 *)fx_tex_get_handle(0x14);
    res21 = (u8 *)tex_bank_get(0);

    u8 *subObj = *(u8 **)(res21 + 0x10) + ((s8)res20[0x44] * 12);

    packedVal1 = ((u64)*(s16 *)(subObj + 10) << 51) |
                 (0x2000000000000000ULL) |
                 ((u64)*(s16 *)(subObj + 6) << 37) |
                 (0x400000000ULL) |
                 ((u64)*(s8 *)(res20 + 0x43) << 30) |
                 ((u64)*(s8 *)(res20 + 0x42) << 26) |
                 ((u64)*(s8 *)(res20 + 0x30) << 20) |
                 ((u64)*(s16 *)(res20 + 10) << 14) |
                 ((u64)*(s16 *)(res20 + 8));

    packedVal2 = ((u64)((res20[0x47] & 1) ? 1 : 0)) |
                 ((u64)((res20[0x47] & 2) ? 1 : 0) << 2);

    packedVal3 = ((u64)*(s16 *)(res20 + 0x2e) << 54) |
                 ((u64)*(s16 *)(res20 + 0x2c) << 40) |
                 ((u64)*(s16 *)(res20 + 0x22) << 34) |
                 ((u64)*(s16 *)(res20 + 0x20) << 20) |
                 ((u64)*(s16 *)(res20 + 0x16) << 14) |
                 ((u64)*(s16 *)(res20 + 0x14));

    *(u64 *)(ctx + 0x310) = packedVal1;
    *(u64 *)(ctx + 0x2f0) = packedVal2;
    *(u64 *)(ctx + 0x300) = packedVal3;
    *(u32 *)(ctx + 0x338) = 1;
    *(u64 *)(ctx + 0x330) |= 0x10000;

    u8 *ctxSub = ctx + 0x340;
    *(u64 *)(ctxSub + 0x90) = packedVal1;
    *(u64 *)(ctxSub + 0x70) = packedVal2;
    *(u64 *)(ctxSub + 0x80) = packedVal3;
    *(u32 *)(ctxSub + 0xb8) = 1;
    *(u64 *)(ctxSub + 0xb0) |= 0x10000;

    *(u64 *)(ctx + 0x280) = 0x48;
    *(u64 *)(ctx + 0x330) |= 0x40000;
    *(u64 *)(ctxSub + 0x00) = 0x48;
    *(u64 *)(ctxSub + 0xb0) |= 0x40000;

    *(u32 *)(ctx + 0x588) = 9;
    *(u64 *)(ctx + 0x600) |= 0x100;
    *(u32 *)(ctx + 0x58c) = 0;
    *(u64 *)(ctx + 0x600) |= 0x200;

    if (ps->flags & 0x20) {
        camera_set_model_matrix(NULL, ps->transformMatrix);
    } else {
        camera_set_model_matrix(NULL, NULL);
    }

    if (cam == NULL) {
        f32 *mat = (f32 *)g_render_state;
        mat[0] = 1.0f; mat[1] = 0.0f; mat[2] = 0.0f; mat[3] = 0.0f;
        mat[4] = 0.0f; mat[5] = 1.0f; mat[6] = 0.0f; mat[7] = 0.0f;
        mat[8] = 0.0f; mat[9] = 0.0f; mat[10] = 1.0f; mat[11] = 0.0f;
        mat[12] = 0.0f; mat[13] = 0.0f; mat[14] = 0.0f; mat[15] = 1.0f;
    } else {
        u8 *src = (u8 *)cam;
        u8 *dst = g_render_state;
        ps2_copy_qword(dst + 0x00, src + 0x00);
        ps2_copy_qword(dst + 0x10, src + 0x10);
        ps2_copy_qword(dst + 0x20, src + 0x20);
        ps2_copy_qword(dst + 0x30, src + 0x30);
    }

    ctx = g_render_state;
    *(u64 *)(ctx + 0x600) |= 1;
    if (ctx[0x40] != 1) {
        ctx[0x40] = 1;
        *(u64 *)(ctx + 0x600) |= 1;
    }

    camera_update_frustum_planes(cam, 0);
    render_load_matrix_block(cam);

    ctx = g_render_state;
    ctxSub = ctx + 0x340;
    *(u64 *)(ctx + 0x600) |= 0x80000000ULL;
    ctx[0x2a4] = (ctx[0x2a4] & ~1) | 1;
    *(u64 *)(ctx + 0x330) |= 0x1000;
    ctxSub[0x24] = (ctxSub[0x24] & ~1) | 1;
    *(u64 *)(ctxSub + 0xb0) |= 0x1000;

    *(f32 *)(ctx + 0x550) = 2048.0f; /* 0x45000000 */
    *(f32 *)(ctx + 0x554) = 2048.0f; /* 0x45000000 */
    *(u32 *)(ctx + 0x558) = 0x44fa0052;
    *(u32 *)(ctx + 0x55c) = 0x44fa0000;
    *(u64 *)(ctx + 0x600) |= (0x20ULL << 32);

    f32 f1 = *(f32 *)((u8 *)cam + 0x47c);
    f32 f0 = *(f32 *)((u8 *)cam + 0x49c);
    *(f32 *)(ctx + 0x568) = *(f32 *)((u8 *)cam + 0x468);
    *(f32 *)(ctx + 0x564) = f1 * f0;
    *(u64 *)(ctx + 0x600) |= (0x40ULL << 32);

    render_flush_dirty_state();

    ctx = g_render_state;
    if (*(s32 *)(ctx + 0x608) != 0) {
        gs_ot_add_copy(*(s32 *)(ctx + 0x574), *(s32 *)((u8 *)(ctx) + 0x608));
        ctx = g_render_state;
        *(s32 *)(ctx + 0x610) += *(s32 *)(ctx + 0x608);
        *(s32 *)(ctx + 0x574) = *(s32 *)(ctx + 0x570) +
                                *(s32 *)(ctx + 0x614) * 160000 +
                                *(s32 *)(ctx + 0x610) * 16;
        *(s32 *)(ctx + 0x608) = 0;
    }

    spr_vif_flush();

    *(u8 *)((u8 *)rendObj + 0x10) = 5;
    *(void ***)((u8 *)rendObj + 0xc) = (void **)&PTR_FUN_001ED940;
    cbTable = *(void ***)((u8 *)rendObj + 0xc);
    ((void (*)(void))cbTable[0])();
    ((void (*)(void *))cbTable[3])(&batch);

    if (ps->transformMatrix == NULL || !(ps->flags & 0x10)) {
        ps2_copy_qword(transVec, ps->origin);
    } else {
        vu0_mat4_mul_vec_1733A0(transVec, ps->transformMatrix, ps->origin);
    }

    alphaVal = ps->alpha;
    alphaInt = (u32)(s32)(alphaVal * 255.0f) & 0xff;

    count = 0;
    if (!(ps->flags & 0x40)) {
        colBuf[0] = ps->r * 255.0f;
        colBuf[1] = ps->g * 255.0f;
        colBuf[2] = ps->b * 255.0f;
        colBuf[3] = (f32)alphaInt;
        ps2_copy_qword(posBuf, transVec);
        posBuf[3] = ps->initSize;
        count = 1;
    }

    for (; node != NULL && !(node->flags & 1); node = node->next) {
        colBuf[count * 4 + 0] = node->color[0] * 255.0f;
        colBuf[count * 4 + 1] = node->color[1] * 255.0f;
        colBuf[count * 4 + 2] = node->color[2] * 255.0f;
        colBuf[count * 4 + 3] = (f32)alphaInt;
        ps2_copy_qword(&posBuf[count * 4], node->pos);
        posBuf[count * 4 + 3] = node->size;
        count++;
        if (count >= 100) {
            break;
        }
    }

    batch.count = count;
    batch.pad = 0;
    batch.positions = posBuf;
    batch.colors = colBuf;

    ((void (*)(void *))cbTable[1])(&batch);
    spr_vif_flush();

    ctx = g_render_state;
    ctxSub = ctx + 0x340;
    ctx[0x2a4] &= ~1;
    *(u64 *)(ctx + 0x330) |= 0x1000;
    ctxSub[0x24] &= ~1;
    *(u64 *)(ctxSub + 0xb0) |= 0x1000;

    render_flush_dirty_state();

    ctx = g_render_state;
    if (*(s32 *)(ctx + 0x608) != 0) {
        gs_ot_add_copy(*(s32 *)(ctx + 0x574), *(s32 *)((u8 *)(ctx) + 0x608));
        ctx = g_render_state;
        *(s32 *)(ctx + 0x610) += *(s32 *)(ctx + 0x608);
        *(s32 *)(ctx + 0x574) = *(s32 *)(ctx + 0x570) +
                                *(s32 *)(ctx + 0x614) * 160000 +
                                *(s32 *)(ctx + 0x610) * 16;
        *(s32 *)(ctx + 0x608) = 0;
    }
}
