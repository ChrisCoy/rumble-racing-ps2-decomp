/* @orig func_001D4690 0x001D4690 */
#include "ps2types.h"

/*
 * func_001D4690
 *
 * Updates GS/render-state registers for a textured quad sprite, flushes pending
 * DMA state if needed (re-reading gp-0x7b50 across calls), computes quad screen
 * coordinates from trigonometric tables using progress ($f12), interpolates color
 * via VU0, and submits the quad to func_0016FD80.
 */

extern u32 tex_bank_get(s32 index); /* func_00164530 */
extern void render_flush_dirty_state(void); /* func_0012DF70 */
extern void gs_ot_add_copy(u32, s32); /* func_0012C340 */
extern void prim_draw(s32, void *, s32, void *, s32); /* func_0016FD80 */

struct SubData {
    u8 pad0[8];
    s16 unk8;
    s16 unkA;
    u8 padC[8];
    s16 unk14;
    s16 unk16;
    u8 pad18[8];
    s16 unk20;
    s16 unk22;
    u8 pad24[8];
    s16 unk2C;
    s16 unk2E;
    s8 unk30;
    u8 pad31[17];
    s8 unk42;
    s8 unk43;
    s8 unk44;
    u8 pad45[2];
    s8 unk47;
};

struct ObjA {
    u8 pad0[0x604];
    struct SubData *sub;
};

struct ObjB {
    u8 pad0[0x5F0];
    f32 scale;
    f32 y;
    f32 z;
    f32 x_mult;
    f32 z_mult;
};

struct ObjC {
    u8 pad0[0x63C];
    f32 factor;
};

struct QuadVertex {
    f32 x, y, z, w;
};

static inline void vu0_lerp4(f32 *dst, const f32 *a, const f32 *b, f32 t) {
    s32 i;
    for (i = 0; i < 4; i++) {
        dst[i] = a[i] + (b[i] - a[i]) * t;
    }
}

void hud_dial_draw_needle(f32 progress, struct ObjC *objC, struct ObjB *objB)
{
    struct ObjA *objA = (struct ObjA *)objB;
    struct SubData *sub = objA->sub;
    u32 ret164 = tex_bank_get(0);
    u8 *calleeTable = *(u8 **)(ret164 + 0x10);
    s16 *entry = (s16 *)(calleeTable + (s32)sub->unk44 * 12);

    u64 v3d0 = (u64)(s64)sub->unk8
             | ((u64)(s64)sub->unkA << 14)
             | ((u64)(s64)sub->unk30 << 20)
             | ((u64)(s64)sub->unk42 << 26)
             | ((u64)(s64)sub->unk43 << 30)
             | ((u64)4 << 32)
             | ((u64)(s64)entry[3] << 37)
             | ((u64)(s64)entry[5] << 51)
             | (1ULL << 61);

    u64 v3b0 = (u64)(((sub->unk47 & 1) ? 1 : 0) | ((sub->unk47 & 2) ? 4 : 0));

    u64 v3c0 = (u64)(s64)sub->unk14
             | ((u64)(s64)sub->unk16 << 14)
             | ((u64)(s64)sub->unk20 << 20)
             | ((u64)(s64)sub->unk22 << 34)
             | ((u64)(s64)sub->unk2C << 40)
             | ((u64)(s64)sub->unk2E << 54);

    u8 *gpA = (u8 *)GP32(-0x7B50);

    *(u64 *)(gpA + 0x3D0) = v3d0;
    *(u64 *)(gpA + 0x3B0) = v3b0;
    *(u64 *)(gpA + 0x3C0) = v3c0;
    *(u32 *)(gpA + 0x3F8) = 1;
    *(u64 *)(gpA + 0x3F0) |= 0x10000ULL;

    gpA = (u8 *)GP32(-0x7B50);
    *(u64 *)(gpA + 0x590) = 0x258ULL;

    gpA = (u8 *)GP32(-0x7B50);
    *(u8 *)(gpA + 0x5A0) &= (u8)~1;

    gpA = (u8 *)GP32(-0x7B50);
    *(u64 *)(gpA + 0x600) |= 0x20000ULL;

    render_flush_dirty_state();

    /* Re-read render-state pointer after func_0012DF70 (it swaps buffers) */
    gpA = (u8 *)GP32(-0x7B50);
    if (*(s32 *)(gpA + 0x608) != 0) {
        gs_ot_add_copy(*(u32 *)(gpA + 0x574), *(s32 *)(gpA + 0x608));
        gpA = (u8 *)GP32(-0x7B50);
        *(s32 *)(gpA + 0x610) += *(s32 *)(gpA + 0x608);
        gpA = (u8 *)GP32(-0x7B50);
        s32 a1 = *(s32 *)(gpA + 0x614);
        *(s32 *)(gpA + 0x574) = *(s32 *)(gpA + 0x570) + a1 * 160000 + (*(s32 *)(gpA + 0x610) << 4);
        gpA = (u8 *)GP32(-0x7B50);
        *(s32 *)(gpA + 0x608) = 0;
    }

    f32 *trig = (f32 *)GP32(0x954);
    f32 angleScaled = (6.2831855f * progress) * 2607.5945f;
    s32 idx = (s32)angleScaled;

    f32 f6 = objB->scale;
    f32 f5 = objC->factor;

    f32 sinVal = trig[idx & 0x3FFF] * f6;
    f32 cosVal = trig[(idx + 0x1000) & 0x3FFF] * f6;

    f32 f4_sin = f5 * sinVal;
    f32 f7 = objB->y + f4_sin;

    f32 f4_cos = f5 * cosVal;
    f32 f2 = objB->z - (1.1f * f4_cos);

    f32 f1 = objB->z_mult * f5;
    f32 f0 = objB->x_mult * f5;

    struct QuadVertex sp50[2] __attribute__((aligned(16)));
    sp50[0].x = f7 - f0;
    sp50[0].y = f2 - f1;
    sp50[0].z = 1.0f;
    sp50[0].w = 1.0f;
    sp50[1].x = f7 + f0;
    sp50[1].y = f2 + f1;
    sp50[1].z = 1.0f;
    sp50[1].w = 1.0f;

    struct QuadVertex sp70[2] __attribute__((aligned(16)));
    sp70[0].x = 0.0f;
    sp70[0].y = 0.0f;
    sp70[0].z = 0.0f;
    sp70[0].w = 1.0f;
    sp70[1].x = 1.0f;
    sp70[1].y = 1.0f;
    sp70[1].z = 0.0f;
    sp70[1].w = 1.0f;

    f32 vecA[4] __attribute__((aligned(16))) = {0.5f, 0.5f, 0.1f, 0.5f};
    f32 vecB[4] __attribute__((aligned(16))) = {0.5f, 0.5f, 0.1f, 0.5f};
    f32 result[4] __attribute__((aligned(16)));
    vu0_lerp4(result, vecA, vecB, progress);

    u8 *gpB = (u8 *)GP32(-0x6640);
    ps2_copy_qword(gpB + 0xC0, result);

    prim_draw(6, sp50, 0, sp70, 2);
}
