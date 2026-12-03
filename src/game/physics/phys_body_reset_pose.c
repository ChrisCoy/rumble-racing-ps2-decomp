/* @orig func_00147610 0x00147610 */
#include "ps2types.h"

struct StateData {
    /* 0x00 */ u128 unk00;
    /* 0x10 */ u128 unk10;
    /* 0x20 */ u128 unk20;
    /* 0x30 */ u128 unk30;
    /* 0x40 */ u128 unk40;
    /* 0x50 */ u8   pad50[0x10];
    /* 0x60 */ u128 unk60;
    /* 0x70 */ u8   pad70[0x10];
    /* 0x80 */ u128 unk80;
    /* 0x90 */ u8   pad90[0x10];
    /* 0xa0 */ f32  vecs[3][4];  /* 0xa0, 0xb0, 0xc0 */
    /* 0xd0 */ f32  posX;
    /* 0xd4 */ f32  height;
    /* 0xd8 */ f32  posZ;
    /* 0xdc */ f32  posW;
};

struct ConfigData {
    /* 0x00 */ u8   pad00[0x10];
    /* 0x10 */ f32  offsets[3];  /* 0x10, 0x14, 0x18 */
    /* 0x1c */ u8   pad1c[0x1c];
    /* 0x38 */ f32  camDist[3];  /* 0x38, 0x3c, 0x40 */
    /* 0x44 */ u8   pad44[0x34];
    /* 0x78 */ f32  baseHeight;  /* 0x78 */
    /* 0x7c */ u8   pad7c[0xa4];
    /* 0x120 */ f32 initVec[4];  /* 0x120 - 0x12c */
};

_Static_assert(__builtin_offsetof(struct StateData, height) == 0xd4, "height");
_Static_assert(__builtin_offsetof(struct ConfigData, camDist) == 0x38, "camDist");
_Static_assert(__builtin_offsetof(struct ConfigData, baseHeight) == 0x78, "baseHeight");
_Static_assert(__builtin_offsetof(struct ConfigData, initVec) == 0x120, "initVec");

struct CallbackObj {
    void *context;
    void (*callback)(f32, void *, void *);
};

struct TargetContext {
    /* 0x00 */ u8 pad00[0x0c];
    /* 0x0c */ struct StateData *state;
    /* 0x10 */ struct ConfigData *config;
    /* 0x14 */ struct CallbackObj *cbObj;
    /* 0x18 */ u8 pad18[4];
    /* 0x1c */ u32 flags;
    /* 0x20 */ u8 pad20[4];
    /* 0x24 */ f32 progress;
};

void phys_body_reset_pose(struct TargetContext *ctx, s32 mode)
{
    struct StateData *state;
    struct ConfigData *cfg;
    s32 axisIdx;
    s32 otherIdx;
    f32 dist;
    f32 targetHeight;

    if (ctx->flags & 0x01000000) {
        return;
    }

    cfg = ctx->config;

    if (mode == 2) {
        axisIdx = 1;
        otherIdx = 0;
        dist = cfg->camDist[2];
    } else if (mode == 1) {
        dist = cfg->camDist[1];
        axisIdx = 0;
        otherIdx = 2;
    } else if (mode == 0) {
        dist = cfg->camDist[0];
        axisIdx = 2;
        otherIdx = 1;
    } else {
        axisIdx = 2;
        otherIdx = 1;
        dist = 0.0f;
    }

    state = ctx->state;

    state->unk00 = (u128){0, 0};
    state->unk20 = state->unk10;
    state->unk10 = (u128){0, 0};
    state->unk40 = (u128){0, 0};

    if (*(s32 *)((u8 *)state + 0x144) < 0) {
        state->unk30 = (u128){0, 0};
        *(u32 *)((u8 *)state + 0x144) &= 0x7fffffff;
    }

    state->unk80 = (u128){0, 0};
    state->unk60 = (u128){0, 0};

    if (state->vecs[mode][1] <= 0.0f) {
        state->vecs[mode][0] = -cfg->initVec[0];
        state->vecs[mode][1] = -cfg->initVec[1];
        state->vecs[mode][2] = -cfg->initVec[2];
        state->vecs[mode][3] = -cfg->initVec[3];

        targetHeight = (0.005f + cfg->baseHeight) + (dist + cfg->offsets[mode]);
        state->height = targetHeight;
    } else {
        state->vecs[mode][0] = cfg->initVec[0];
        state->vecs[mode][1] = cfg->initVec[1];
        state->vecs[mode][2] = cfg->initVec[2];
        state->vecs[mode][3] = cfg->initVec[3];

        targetHeight = (0.005f + cfg->baseHeight) + (dist - cfg->offsets[mode]);
        state->height = targetHeight;
    }

    ps2_vcross_norm((f32 *)&state->vecs[axisIdx], (const f32 *)&state->vecs[mode], (const f32 *)&state->vecs[otherIdx]);
    ps2_vcross_norm((f32 *)&state->vecs[otherIdx], (const f32 *)&state->vecs[axisIdx], (const f32 *)&state->vecs[mode]);

    if (ctx->cbObj != NULL) {
        ctx->cbObj->callback(0.0f, ctx, ctx->cbObj);
    }

    ctx->flags &= 0xfdff7fff;
    ctx->progress = 1.0f;
}
