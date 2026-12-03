/* @orig func_001CAD20 0x001CAD20 */
#include "ps2types.h"

/*
 * func_001CAD20:
 * Initializes particle/debris data structs in an array based on count and base pointer from arg0.
 * Sets up a transform matrix on stack, applies rotation and vector transformation,
 * and sets velocity, size, and trigonometric lookup values.
 */

extern s32 math_rand_next_a(void); /* func_00127ED0 */
extern void math_euler_to_matrix(f32 rotX, f32 rotY, f32 rotZ, void *matrixOut); /* func_00121780 */

extern f32 D_001F1EE0; /* 0x7f0($gp) */
extern u128 D_001F1EF0; /* 0x800($gp) - offset vector */
extern f32 *D_001F2044; /* 0x954($gp) - trig table */

typedef struct ParticleItem {
    u128 pos;        /* 0x00 */
    f32 unk10;       /* 0x10 */
    f32 unk14;       /* 0x14 */
    f32 unk18;       /* 0x18 */
    f32 unk1C;       /* 0x1C */
    f32 scaleX;      /* 0x20 */
    f32 scaleY;      /* 0x24 */
    f32 scaleZ;      /* 0x28 */
    f32 scaleW;      /* 0x2C */
    u8 pad30[0x20];
    f32 val50;       /* 0x50 */
    u8 pad54[0xC];
    f32 val60;       /* 0x60 */
    u8 pad64[0x1C];
} ParticleItem;

typedef struct InitParams {
    s32 count;
    ParticleItem *items;
} InitParams;

typedef struct Matrix4x4 {
    f32 m[4][4];
} Matrix4x4;

void fx_weather_init_particles(InitParams *params) {
    Matrix4x4 mat;
    f32 vec[4];
    s32 count;
    ParticleItem *item;

    vec[0] = *(f32 *)((u8 *)&D_001F1EE0) * 0.8f;
    vec[1] = 0.0f;
    vec[2] = 0.0f;
    vec[3] = 0.0f;

    mat.m[0][0] = 1.0f; mat.m[0][1] = 0.0f; mat.m[0][2] = 0.0f; mat.m[0][3] = 0.0f;
    mat.m[1][0] = 0.0f; mat.m[1][1] = 1.0f; mat.m[1][2] = 0.0f; mat.m[1][3] = 0.0f;
    mat.m[2][0] = 0.0f; mat.m[2][1] = 0.0f; mat.m[2][2] = 1.0f; mat.m[2][3] = 0.0f;
    mat.m[3][0] = 0.0f; mat.m[3][1] = 0.0f; mat.m[3][2] = 0.0f; mat.m[3][3] = 1.0f;

    count = params->count;
    item = params->items;

    while (count > 0) {
        u32 r1, r2, r3, r4;
        f32 angleX, angleZ;
        f32 scale;
        f32 factor;
        u32 trigIndex;

        r1 = (u32)math_rand_next_a();
        r1 = (r1 << 9) >> 9;
        angleX = (*(f32 *)&(u32){ r1 | 0x3f800000 } - 1.0f) * 6.2831855f;

        r2 = (u32)math_rand_next_a();
        r2 = (r2 << 9) >> 9;
        angleZ = (*(f32 *)&(u32){ r2 | 0x3f800000 } - 1.0f) * 1.5707964f;

        math_euler_to_matrix(angleX, 0.0f, angleZ, &mat);

        {
            f32 tx = mat.m[0][0] * vec[0] + mat.m[1][0] * vec[1] + mat.m[2][0] * vec[2] + mat.m[3][0] * vec[3];
            f32 ty = mat.m[0][1] * vec[0] + mat.m[1][1] * vec[1] + mat.m[2][1] * vec[2] + mat.m[3][1] * vec[3];
            f32 tz = mat.m[0][2] * vec[0] + mat.m[1][2] * vec[1] + mat.m[2][2] * vec[2] + mat.m[3][2] * vec[3];
            f32 tw = mat.m[0][3] * vec[0] + mat.m[1][3] * vec[1] + mat.m[2][3] * vec[2] + mat.m[3][3] * vec[3];

            f32 *outPos = (f32 *)&item->pos;
            f32 *offset = (f32 *)&D_001F1EF0;

            ty *= 0.5f;

            outPos[0] = tx + offset[0];
            outPos[1] = ty + offset[1];
            outPos[2] = tz + offset[2];
            outPos[3] = tw + offset[3];
        }

        r3 = (u32)math_rand_next_a();
        r3 = (r3 << 9) >> 9;
        scale = (*(f32 *)&(u32){ r3 | 0x3f800000 } - 1.0f) * 96.0f;
        item->scaleX = scale;
        item->scaleY = scale;
        item->scaleZ = scale;

        if (count & 1) {
            factor = 0.3f;
        } else {
            factor = 0.5f;
        }

        r4 = (u32)math_rand_next_a();
        r4 = (r4 << 9) >> 9;
        item->scaleW = (1.0f - factor * (*(f32 *)&(u32){ r4 | 0x3f800000 } - 1.0f)) * 176.0f;

        item->val60 = 0.0f;
        item->val50 = 25.0f;
        item->unk1C = item->val50 * 0.5f;

        trigIndex = (u32)(item->val60 * 2607.5945f);
        item->unk10 = *(f32 *)((u8 *)D_001F2044 + ((trigIndex & 0x3FFF) << 2));
        item->unk14 = *(f32 *)((u8 *)D_001F2044 + (((trigIndex + 0x1000) & 0x3FFF) << 2));

        item++;
        count--;
    }
}
