/* @orig func_00160640 0x00160640 */
#include "ps2types.h"

typedef struct ObjContext {
    f32 bases[4][4];       /* 0x00 .. 0x3F */
    f32 unused_40[16];     /* 0x40 .. 0x7F */
    f32 scale[4];          /* 0x80 .. 0x8F */
    s8  count;             /* 0x90 */
    u8  dirty;             /* 0x91 */
    u8  pad92;             /* 0x92 */
    s8  has_scale;         /* 0x93 */
} ObjContext;

typedef struct TargetObj {
    f32 mat[3][4];         /* 0x00 .. 0x2F */
    u8  pad[0x44];         /* 0x30 .. 0x73 */
    ObjContext *ctx;       /* 0x74 */
} TargetObj;

void render_obj_build_light_mtx(TargetObj *obj) {
    ObjContext *ctx = obj->ctx;
    f32 scaled[3][4];
    const f32 (*src)[4];
    f32 trans[3][3];
    f32 out[4][4];
    s32 i, j;

    if (ctx->has_scale != 0) {
        for (i = 0; i < 3; i++) {
            f32 sc = ctx->scale[i];
            for (j = 0; j < 4; j++) {
                scaled[i][j] = obj->mat[i][j] * sc;
            }
        }
        src = scaled;
    } else {
        src = obj->mat;
    }

    for (i = 0; i < 3; i++) {
        for (j = 0; j < 3; j++) {
            trans[i][j] = src[j][i];
        }
    }

    if (ctx->has_scale != 0) {
        for (i = 0; i < 3; i++) {
            f32 sc = ctx->scale[i];
            for (j = 0; j < 3; j++) {
                trans[i][j] *= sc;
            }
        }
    }

    for (i = 0; i < 4; i++) {
        for (j = 0; j < 4; j++) {
            out[i][j] = 0.0f;
        }
    }
    out[3][3] = 1.0f;

    /* Column 0 */
    {
        const f32 *v = ctx->bases[0];
        out[0][0] = trans[0][0] * v[0] + trans[1][0] * v[1] + trans[2][0] * v[2];
        out[1][0] = trans[0][1] * v[0] + trans[1][1] * v[1] + trans[2][1] * v[2];
        out[2][0] = trans[0][2] * v[0] + trans[1][2] * v[1] + trans[2][2] * v[2];
    }

    if (ctx->count >= 2) {
        const f32 *v = ctx->bases[1];
        out[0][1] = trans[0][0] * v[0] + trans[1][0] * v[1] + trans[2][0] * v[2];
        out[1][1] = trans[0][1] * v[0] + trans[1][1] * v[1] + trans[2][1] * v[2];
        out[2][1] = trans[0][2] * v[0] + trans[1][2] * v[1] + trans[2][2] * v[2];
        if (ctx->count >= 3) {
            const f32 *v2 = ctx->bases[2];
            out[0][2] = trans[0][0] * v2[0] + trans[1][0] * v2[1] + trans[2][0] * v2[2];
            out[1][2] = trans[0][1] * v2[0] + trans[1][1] * v2[1] + trans[2][1] * v2[2];
            out[2][2] = trans[0][2] * v2[0] + trans[1][2] * v2[1] + trans[2][2] * v2[2];
        }
    }

    for (i = 0; i < 4; i++) {
        for (j = 0; j < 4; j++) {
            ctx->bases[i][j] = out[i][j];
        }
    }
    ctx->dirty = 0;
}
