/* @orig func_001343D0 0x001343D0 */
#include "ps2types.h"

/* Forward declarations of external functions */
extern s32 math_rand_next_a(void);
extern void fx_particle_sim_update(f32 dt, void *obj);
extern s32 audio_3d_channel_start(u16 id, void *target, f32 param1, f32 param2);

struct SubTarget {
    u8 pad0[0x90];
    f32 unk90;
    f32 unk94;
    u32 unk98;
    u32 unk9C;
    f32 unkA0;
    f32 unkA4;
    f32 unkA8;
    f32 unkAC;
};

struct TargetCtx {
    u8 pad0[4];
    struct SubTarget *sub;      /* 0x04 */
    u32 unk08;                  /* 0x08 */
    u32 unk0C;                  /* 0x0C */
    u32 unk10;                  /* 0x10 */
    u32 unk14;                  /* 0x14 */
    f32 unk18;                  /* 0x18 */
    f32 unk1C;                  /* 0x1C */
    f32 unk20;                  /* 0x20 */
    f32 unk24;                  /* 0x24 */
    u32 flags;                  /* 0x28 */
    f32 unk2C;                  /* 0x2C */
    f32 unk30;                  /* 0x30 */
    f32 unk34;                  /* 0x34 */
    f32 unk38;                  /* 0x38 */
    f32 unk3C;                  /* 0x3C */
    f32 unk40;                  /* 0x40 */
    f32 timer;                  /* 0x44 */
    s32 state;                  /* 0x48 */
    u8 pad4C[4];                /* 0x4C */
    s16 soundId;                /* 0x50 */
    s16 pad52;                  /* 0x52 */
    s32 soundHandle;            /* 0x54 */
};

/*
 * func_001343D0:
 * Updates timed state/parameters on an object context, triggering sound playback
 * and alternating animation/movement parameters when the timer expires.
 */
void fx_emitter_update(struct TargetCtx *ctx, f32 dt) {
    if ((ctx->flags & 4) == 0) {
        if (ctx->soundHandle < 0 && ctx->soundId > 0) {
            ctx->soundHandle = audio_3d_channel_start((u16)ctx->soundId, (u8 *)ctx->sub + 0x150, 1.0f, 1.0f);
        }

        ctx->timer -= dt;
        if (ctx->timer <= 0.0f) {
            union {
                u32 u;
                f32 f;
            } randFloat;

            if (ctx->state == 0) {
                ctx->state = 1;
                randFloat.u = ((u32)math_rand_next_a() & 0x7FFFFF) | 0x3F800000;
                ctx->timer = ctx->unk38 + ctx->unk40 * (randFloat.f - 1.0f);

                ctx->sub->unk90 = ctx->unk30;
                ctx->sub->unk94 = (ctx->unk30 == 0.0f) ? 0.0f : 0x1.47ae140000000p-7f /* 0x3C23D70A (orig; decimal 0.010000001 rounds elsewhere) */; /* 0x3C23D70A */
                ctx->sub->unk98 = ctx->unk0C;
                ctx->sub->unk9C = ctx->unk14;
                ctx->sub->unkA0 = ctx->unk24 * 0.5f;
                ctx->sub->unkA4 = ctx->unk24;
                ctx->sub->unkA8 = ctx->unk18;

                f32 scaled = ctx->sub->unkA0 * ctx->sub->unk90;
                f32 threshold = 0.0625f; /* 0x3D800000 */
                if (scaled > threshold) {
                    scaled = threshold;
                }
                ctx->sub->unkAC = scaled + ctx->unk1C;
            } else {
                ctx->state = 0;
                randFloat.u = ((u32)math_rand_next_a() & 0x7FFFFF) | 0x3F800000;
                ctx->timer = ctx->unk34 + ctx->unk3C * (randFloat.f - 1.0f);

                ctx->sub->unk90 = ctx->unk2C;
                ctx->sub->unk94 = (ctx->unk2C == 0.0f) ? 0.0f : 0x1.47ae140000000p-7f /* 0x3C23D70A (orig; decimal 0.010000001 rounds elsewhere) */; /* 0x3C23D70A */
                ctx->sub->unk98 = ctx->unk08;
                ctx->sub->unk9C = ctx->unk10;
                ctx->sub->unkA0 = ctx->unk20 * 0.5f;
                ctx->sub->unkA4 = ctx->unk20;
                ctx->sub->unkA8 = ctx->unk18;

                f32 scaled = ctx->sub->unkA0 * ctx->sub->unk90;
                f32 threshold = 0.0625f; /* 0x3D800000 */
                if (scaled > threshold) {
                    scaled = threshold;
                }
                ctx->sub->unkAC = scaled + ctx->unk1C;
            }
        }

        fx_particle_sim_update( dt, ctx->sub);
    }
}
