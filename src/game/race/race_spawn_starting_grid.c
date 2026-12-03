/* @orig func_0017B500 0x0017B500 */
#include "ps2types.h"
#include <stddef.h>

/* Forward declarations of callees */
extern s16 ai_cnet_get_next_node(void *obj, s32 idx);
extern f32 track_query_ground(void *pLastPoly, f32 *pos, f32 *outNormal);   /* height in $f0 */
extern s32 actor_create(void *arg0);
extern s32 track_ai_find_nearest_node(void *arg0, s32 arg1);
extern void actor_ai_car_dispatch(void);
extern void actor_car_dispatch(void);

extern u8 D_0022871B;

static inline f32 fconst_hi(u32 hi16) {
    union { u32 u; f32 f; } cv;
    cv.u = hi16 << 16;
    return cv.f;
}

static inline void vu0_sub_norm_xyz(f32 *dst, const f32 *a, const f32 *b) {
    /* lqc2 ignores the low 4 address bits: the callers' +4 addresses load the aligned qwords below them */
    a = (const f32 *)((u32)a & ~15u);
    b = (const f32 *)((u32)b & ~15u);
    f32 x = a[0] - b[0];
    f32 y = a[1] - b[1];
    f32 z = a[2] - b[2];
    f32 lsq = (x * x + y * y) + z * z;
    f32 inv = ps2_rsqrtf_rz(lsq);
    dst[0] = x * inv;
    dst[1] = y * inv;
    dst[2] = z * inv;
}

static inline void vu0_cross_norm4(f32 *dst, const f32 *a, const f32 *b) {
    f32 x = a[1] * b[2] - a[2] * b[1];
    f32 y = a[2] * b[0] - a[0] * b[2];
    f32 z = a[0] * b[1] - a[1] * b[0];
    f32 lsq = ((x * x + y * y) + z * z) + 0.0f;
    f32 inv = ps2_rsqrtf_rz(lsq);
    dst[0] = x * inv;
    dst[1] = y * inv;
    dst[2] = z * inv;
    dst[3] = 0.0f;
}

typedef struct SpawnBlock {
    s32 id;           /* +0x00 (sp+0x40) */
    u8 type;          /* +0x04 (sp+0x44) */
    u8 pad05[3];      /* +0x05 */
    f32 x;            /* +0x08 (sp+0x48) */
    f32 y;            /* +0x0C (sp+0x4C) ground height */
    f32 z;            /* +0x10 (sp+0x50) */
    u32 flags;        /* +0x14 (sp+0x54) */
    s16 param0;       /* +0x18 (sp+0x58) */
    s16 param1;       /* +0x1A (sp+0x5A) */
    u8 byte0;         /* +0x1C (sp+0x5C) */
    u8 byte1;         /* +0x1D (sp+0x5D) */
    u8 byte2;         /* +0x1E (sp+0x5E) */
    u8 byte3;         /* +0x1F (sp+0x5F) */
    u8 byte4;         /* +0x20 (sp+0x60) */
    u8 pad21;         /* +0x21 (sp+0x61) */
    s16 word0;        /* +0x22 (sp+0x62) */
    u8 pad24[0x0C];   /* +0x24..0x2F (sp+0x64..0x6F) */
    void *callback;   /* +0x30 (sp+0x70) */
    u32 unk1;         /* +0x34 (sp+0x74) */
    void *pObj;       /* +0x38 (sp+0x78) */
    u32 unk2;         /* +0x3C (sp+0x7C) */
} SpawnBlock;
_Static_assert(offsetof(SpawnBlock, flags) == 0x14, "flags");
_Static_assert(offsetof(SpawnBlock, word0) == 0x22, "word0");
_Static_assert(offsetof(SpawnBlock, callback) == 0x30, "callback");
_Static_assert(offsetof(SpawnBlock, pObj) == 0x38, "pObj");
_Static_assert(sizeof(SpawnBlock) == 0x40, "SpawnBlock size");

/*
 * func_0017B500
 *
 * Initializes race starting grid and spawns all racer objects using spline direction,
 * ground height queries, VU0 orientation frame orthonormalization, and AI priority sort.
 */
/* The original uses only s0/s1 and no callee-saved FPRs: keep GCC off the rest (callees spill them; it also
   keeps this frame below the in-place locals). */
register u32 __res_s2 __asm__("$18");
register u32 __res_s3 __asm__("$19");
register u32 __res_s4 __asm__("$20");
register u32 __res_s5 __asm__("$21");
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

/* -Os keeps this frame below the in-place locals at $sp+48 (-O1 spills more). */
void race_spawn_starting_grid(void) __attribute__((optimize("Os")));
void race_spawn_starting_grid(void) {
    s32 i, j;
    s32 target_idx;
    s32 spline_idx;

    GP32(0xB80) = (s32)GP8(0xA80);

    for (i = 0; i < (s32)GP32(0x1200); i++) {
        s16 *ptr = (s16 *)((void **)(ps2_gp + 0x1180))[i];
        if (*ptr == 0) {
            GP32(0x1050) = (u32)ptr;
            break;
        }
    }

    target_idx = track_ai_find_nearest_node((f32 *)(ps2_gp + 0x10F0), 1);
    spline_idx = ai_cnet_get_next_node((void *)GP32(0x1050), target_idx);

    {
        f32 *base_obj = (f32 *)GP32(0x1050);
        vu0_sub_norm_xyz((f32 *)(ps2_gp + 0x1100), &base_obj[spline_idx * 8 + 1], &base_obj[target_idx * 8 + 1]);
    }

    GP32(0xB80) = (s32)GP8(0xA80);

    for (i = 0; i < (s32)GP32(0xB80); i++) {
        f32 dist;
        /* The original's position vector is sp+48 and the spawn block sp+64 of its 128-byte frame (0016C150 reads
           the block's unwritten bytes too): build both in place in the frame_parity padding. */
        struct { SpawnBlock params; } *stkp;
        struct { f32 pos[4]; } *qp;
#define stk (*stkp)
        s32 obj;
        u8 *obj_base;

        { u8 *sb_ = (u8 *)__builtin_stack_address(); __asm__ volatile("" : "+r"(sb_)); stkp = (__typeof__(stkp))(sb_ + 64); }   /* opaque $sp + 64 */
        { u8 *sb_ = (u8 *)__builtin_stack_address(); __asm__ volatile("" : "+r"(sb_)); qp = (__typeof__(qp))(sb_ + 48); }   /* opaque $sp + 48 */
        stk.params.id = i + 10000;
        dist = fconst_hi(0x3fc8) * (f32)i;

        if (GP8(0xA80) == 2) {
            dist = 0.0f;
        } else if (GP8(0xA80) == 8 && D_0022871B == 7 && i == 6) {
            dist = fconst_hi(0x412f);
        }

        qp->pos[0] = GPF32(0x10F0) - GPF32(0x1100) * dist;
        qp->pos[2] = GPF32(0x10F8) - GPF32(0x1108) * dist;

        if ((i & 1) != 0) {
            f32 k = fconst_hi(0x3f20);
            qp->pos[0] += k * GPF32(0x1108);
            qp->pos[2] -= k * GPF32(0x1100);
        } else {
            f32 k = fconst_hi(0x3f20);
            qp->pos[0] -= k * GPF32(0x1108);
            qp->pos[2] += k * GPF32(0x1100);
        }

        stk.params.x = qp->pos[0];
        stk.params.z = qp->pos[2];
        stk.params.y = track_query_ground(0, qp->pos, 0);

        stk.params.flags = 0xc;
        stk.params.param0 = 8000;
        stk.params.param1 = 1;
        stk.params.byte0 = (&GP8(0xA84))[i * 8];
        stk.params.byte2 = 0;
        stk.params.byte3 = 0;
        stk.params.byte4 = 0;
        stk.params.word0 = 0;
        stk.params.pObj = &stk.params.id;
        stk.params.unk1 = 0;
        stk.params.unk2 = 0;

        if ((s8)(&GP8(0xA81))[i * 8] < 0) {
            stk.params.type = 7;
            stk.params.callback = (void *)actor_ai_car_dispatch;
            stk.params.byte1 = 0;
            obj = actor_create(&stk.params.callback);
        } else {
            stk.params.type = 1;
            stk.params.byte1 = 0xff;
            stk.params.callback = (void *)actor_car_dispatch;
            obj = actor_create(&stk.params.callback);
        }

        ((void **)(ps2_gp + 0xB90))[i] = (void *)obj;

        obj_base = *(u8 **)(obj + 0xec);
        {
            u8 *sub1 = *(u8 **)(obj_base + 0x10);
            u8 *sub2 = *(u8 **)(obj_base + 0xc);

            track_query_ground((void *)*(u32 *)(sub1 + 0xc), (f32 *)(sub2 + 0xd0), (f32 *)(sub2 + 0xb0));

            vu0_cross_norm4((f32 *)(sub2 + 0xa0), (f32 *)(sub2 + 0xb0), (f32 *)(sub2 + 0xc0));
            vu0_cross_norm4((f32 *)(sub2 + 0xc0), (f32 *)(sub2 + 0xa0), (f32 *)(sub2 + 0xb0));
        }
    }

    {
        u8 order = 0;
        for (i = 0; i < (s32)GP32(0xB80); i++) {
            u8 *obj = (u8 *)((void **)(ps2_gp + 0xB90))[i];
            if (obj[0xc6] == 7) {
                u8 *sub = *(u8 **)(obj + 0x158);
                sub[0x3d] = order++;
            }
        }
    }

    for (i = 0; i < (s32)GP32(0xB80); i++) {
        u8 *obj_i = (u8 *)((void **)(ps2_gp + 0xB90))[i];
        if (obj_i[0xc6] == 7) {
            u8 *sub_i = *(u8 **)(obj_i + 0x158);
            for (j = 0; j < (s32)GP32(0xB80); j++) {
                if (i != j) {
                    u8 *obj_j = (u8 *)((void **)(ps2_gp + 0xB90))[j];
                    if (obj_j[0xc6] == 7) {
                        u8 *sub_j = *(u8 **)(obj_j + 0x158);
                        u8 pi = sub_i[0x3b];
                        u8 pj = sub_j[0x3b];
                        u8 oi = sub_i[0x3d];
                        u8 oj = sub_j[0x3d];

                        if ((pj < pi && oj < oi) || (pi < pj && oi < oj)) {
                            sub_j[0x3d] = oi;
                            sub_i[0x3d] = oj;
                        }
                    }
                }
            }
        }
    }
}
