/* @orig func_001B9550 0x001B9550 */
#include "ps2types.h"

/*
 * func_001B9550: Updates entity orientation/position timers, computes trigonometric
 * directional vector using a sin/cos lookup table, invokes collision/subsystem callback,
 * checks distance between vectors using vector subtraction and length comparison,
 * and updates an auxiliary timer when targets are within range.
 */

extern s32 math_rand_next_a(void);
extern void fx_bolt_spawn_arc(void *arg0, void *arg1, void *arg2);

extern f32 *D_001F2044;
extern u8 D_001E9700[];

struct EntitySub {
    u8 pad0[0x84];
    s32 rate;
};

struct EntityTarget {
    u8 pad0[0xc];
    u8 *data;
};

struct EntityContext {
    u8 pad0[0x40];
    f32 pos[4];          /* 0x40 */
    f32 scale;           /* 0x50 */
    u8 pad54[0x8];
    f32 timer1;          /* 0x5c */
    f32 timer2;          /* 0x60 */
    u8 pad64[0x8];
    struct EntityTarget *target; /* 0x6c */
    struct EntitySub *sub70;     /* 0x70 */
    struct {
        u8 pad0[0x40];
        void *targetPtr;         /* 0x40 */
        u8 pad44[0x40];
        s32 rate;                /* 0x84 */
    } *sub74;                    /* 0x74 */
};

static inline f32 random_float_0_1(void) {
    union {
        u32 u;
        f32 f;
    } conv;
    conv.u = (((u32)math_rand_next_a() << 9) >> 9) | 0x3f800000;
    return conv.f - 1.0f;
}

void fx_ring_update(f32 dt, struct EntityContext *ctx) {
    if (ctx->sub70 != NULL) {
        ctx->timer1 -= dt;
        if (ctx->timer1 <= 0.0f) {
            f32 r1 = random_float_0_1() * 6.2831855f;   /* 2.0 * PI */
            f32 r2 = (random_float_0_1() * 3.1415927f - 1.5707964f); /* angle */
            s32 idx2 = (s32)(r2 * 2607.5945f);
            s32 idx1 = (s32)(r1 * 2607.5945f);
            
            f32 sin2 = D_001F2044[idx2 & 0x3fff];
            f32 cos2 = D_001F2044[(idx2 + 0x1000) & 0x3fff];
            f32 sin1 = D_001F2044[idx1 & 0x3fff];
            f32 cos1 = D_001F2044[(idx1 + 0x1000) & 0x3fff];
            
            f32 vec[4];
            vec[0] = ctx->scale * (cos1 * cos2);
            vec[1] = ctx->scale * (sin1 * cos2);
            vec[2] = ctx->scale * sin2;
            vec[3] = 1.0f;

            fx_bolt_spawn_arc(ctx->sub70, D_001E9700, vec);
            ctx->timer1 = 0.25f / (f32)ctx->sub70->rate;
        }
    }

    if (ctx->target != NULL) {
        f32 diff[4];
        f32 *tgt = (f32 *)(ctx->target->data + 0xd0);
        f32 distSq;

        diff[0] = tgt[0] - ctx->pos[0];
        diff[1] = tgt[1] - ctx->pos[1];
        diff[2] = tgt[2] - ctx->pos[2];
        diff[3] = tgt[3] - ctx->pos[3];

        distSq = diff[0] * diff[0] + diff[1] * diff[1] + diff[2] * diff[2] + diff[3] * diff[3];

        if (__builtin_sqrtf(distSq) < 1.5625f) {
            ctx->sub74->targetPtr = ctx->target->data + 0xa0;
        } else {
            ctx->sub74->targetPtr = NULL;
        }
    }

    if (ctx->sub74 != NULL && ctx->sub74->targetPtr != NULL) {
        ctx->timer2 -= dt;
        if (ctx->timer2 <= 0.0f) {
            fx_bolt_spawn_arc(ctx->sub74, D_001E9700, D_001E9700);
            ctx->timer2 = (0.25f / (f32)ctx->sub74->rate) * (random_float_0_1() * 4.0f + 1.0f);
        }
    }
}
