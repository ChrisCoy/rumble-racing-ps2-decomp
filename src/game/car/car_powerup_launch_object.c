/* @orig func_00146F50 0x00146F50 */
#include "ps2types.h"

/*
 * func_00146F50:
 * Calculates positions/vectors (via VU0 / COP2 or sub-function func_00146C30),
 * prepares a parameter structure on the stack, and passes it to func_0014B4F0.
 */

struct Node;
struct UnknownSub;

struct Context {
    u8 pad0[0xc];
    u8 *vecData;         /* +0x0c */
    f32 *scalarData;     /* +0x10 */
    u8 pad14[0x9f4];
    u32 flags;           /* +0xa08 */
};

struct ParamBlock {
    f32 color[4];        /* +0x90: 1.0f, 1.0f, 1.0f, 0.0f */
    f32 val_a0;          /* +0xa0: 453.414825f (0x43e2b519) */
    f32 val_a4;          /* +0xa4: 2.011531f (0x4000bce5) */
    f32 val_a8;          /* +0xa8: 0.25f (0x3e800000) */
    f32 val_ac;          /* +0xac: 0.75f (0x3f400000) */
    f32 val_b0;          /* +0xb0: 60.0f (0x42700000) */
    u32 pad_b4;          /* +0xb4: 0 */
};

extern struct Node *res_find(s32 key1, s32 key2);
extern s32 car_powerup_find_target(f32 unused_f12, f32 dt, f32 arg2_f, void *car, f32 *out_vel, f32 *out_pos, f32 *out_pred);
extern void phys_prop_spawn_cluster(void *gp_res, u32 nodeVal, void *vecB, void *vecA, s32 mode, u32 extraFlags);

extern u8 D_0000F870; /* GP-relative data at -0x790 */

void car_powerup_launch_object(f32 param_1, struct Context *ctx) {
    u8 vecB[16];          /* sp+0x40 */
    u8 vecA[16];          /* sp+0x50 */
    u8 pad80;             /* sp+0x80 */
    f32 params[10];       /* sp+0x90 */
    u8 vecC[16];          /* sp+0xc0 */
    struct Node *node;
    u32 nodeVal;

    node = res_find(0x6f336420, 0x1390);
    nodeVal = *(u32 *)node;

    if (param_1 > 0.0f) {
        /* original: f12=param_1, f13=0.5, f14=0.0, a0=ctx, a1=sp+0x50 (vel), a2=sp+0x40 (pos), a3=sp+0xc0 */
        car_powerup_find_target(param_1, 0.5f, 0.0f, ctx, (f32 *)vecA, (f32 *)vecB, (f32 *)vecC);
    } else {
        /*
         * VU0 / COP2 vector math instructions:
         * lqc2 vf1, 0xc0(vecData); sub.s f0, f1, 0.125f; qmtc2 vf2, f0; vmulbc vf1, vf1, vf2.x
         * lqc2 vf2, 0xb0(vecData); qmtc2 vf3, scalarData[11]; vmulbc vf2, vf2, vf3.x
         * lqc2 vf3, 0xd0(vecData); vadd vf1, vf3, vf1; vadd vf1, vf2, vf1; sqc2 vf1, vecA
         * lqc2 vf1, 0x60(vecData); qmtc2 vf2, 0.5f; vmulbc vf1, vf1, vf2.x; sqc2 vf1, vecB
         */
        f32 scale1 = ctx->scalarData[12] - 0.125f; /* 0x30 / 4 */
        f32 scale2 = ctx->scalarData[11];          /* 0x2c / 4 */
        f32 *v_c0 = (f32 *)(ctx->vecData + 0xc0);
        f32 *v_b0 = (f32 *)(ctx->vecData + 0xb0);
        f32 *v_d0 = (f32 *)(ctx->vecData + 0xd0);
        f32 *v_60 = (f32 *)(ctx->vecData + 0x60);
        f32 *outA = (f32 *)vecA;
        f32 *outB = (f32 *)vecB;
        s32 i;

        for (i = 0; i < 4; i++) {
            /* original: sum -> sp+0x40 (vecB, position), v60*0.5 -> sp+0x50 (vecA, velocity) */
            outB[i] = v_d0[i] + (v_c0[i] * scale1) + (v_b0[i] * scale2);
            if (i < 3) {
                outA[i] = v_60[i] * 0.5f;
            }
        }
        outA[3] = v_60[3]; /* vmove.w: w is not scaled */
    }

    pad80 = 0;

    params[0] = 1.0f;           /* 0x90 */
    params[1] = 1.0f;           /* 0x94 */
    params[2] = 1.0f;           /* 0x98 */
    *(u32 *)&params[3] = 0;     /* 0x9c */
    *(u32 *)&params[4] = 0x43e2b519; /* 0xa0 */
    *(u32 *)&params[5] = 0x4000bce5; /* 0xa4 */
    params[6] = 0.25f;          /* 0xa8 (0x3e800000) */
    params[7] = 0.75f;          /* 0xac (0x3f400000) */
    params[8] = 60.0f;          /* 0xb0 (0x42700000) */
    *(u32 *)&params[9] = 0;     /* 0xb4 */

    phys_prop_spawn_cluster(&D_0000F870, nodeVal, (void *)vecB, (void *)vecA, 0xb, ctx->flags);
}
