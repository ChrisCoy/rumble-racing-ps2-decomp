/* @orig func_0014E0C0 0x0014E0C0 */
#include "ps2types.h"

/*
 * func_0014E0C0
 *
 * Accumulates vector and scalar data across 2 outer iterations and 4 inner iterations
 * when floating-point values are negative. Updates tracking variables, counts valid hits,
 * and normalizes the accumulated vectors by the count if count >= 2.
 * Uses VU0 / COP2 vector operations for 128-bit vector accumulation and scalar multiplication.
 */

struct Vector4 {
    f32 x;
    f32 y;
    f32 z;
    f32 w;
};

struct HitInfo {
    u8 pad[11];
    u8 flag;
};

struct TargetData {
    u8 pad_00[0xd0];
    struct Vector4 acc_vec0;       /* 0xd0 */
    struct Vector4 acc_vec1;       /* 0xe0 */
    s16 count;                     /* 0xf0 */
    u8 unk_f2;                     /* 0xf2 */
    u8 flag_f3;                    /* 0xf3 */
    f32 max_abs_val;               /* 0xf4 */
    u8 pad_f8[4];
    u32 unk_fc;                    /* 0xfc */
    u8 pad_100[0x190];
    struct Vector4 v0[2][4];       /* 0x290 (offset within loop: iVar8*0x40 + 0x290 + iVar7*0x10) */
    struct Vector4 v1[2][4];       /* 0x310 */
    f32 val[2][4];                 /* 0x390 */
    struct HitInfo *hits[2][4];    /* 0x3b0 */
};

void phys_box_average_ground_contacts(struct TargetData *data) {
    s32 i;
    s32 j;

    data->count = 0;
    data->max_abs_val = 0.0f;
    data->unk_f2 = 0;
    data->unk_fc = 0;

    data->acc_vec0.x = 0.0f;
    data->acc_vec0.y = 0.0f;
    data->acc_vec0.z = 0.0f;
    data->acc_vec0.w = 0.0f;

    data->acc_vec1.x = 0.0f;
    data->acc_vec1.y = 0.0f;
    data->acc_vec1.z = 0.0f;
    data->acc_vec1.w = 0.0f;

    for (i = 0; i < 2; i++) {
        for (j = 0; j < 4; j++) {
            f32 val = data->val[i][j];
            if (val < 0.0f) {
                f32 neg_val = -val;
                if (data->max_abs_val < neg_val) {
                    data->max_abs_val = neg_val;
                }

                data->acc_vec0.x += data->v0[i][j].x;
                data->acc_vec0.y += data->v0[i][j].y;
                data->acc_vec0.z += data->v0[i][j].z;
                data->acc_vec0.w += data->v0[i][j].w;

                data->acc_vec1.x += data->v1[i][j].x;
                data->acc_vec1.y += data->v1[i][j].y;
                data->acc_vec1.z += data->v1[i][j].z;
                data->acc_vec1.w += data->v1[i][j].w;

                data->count++;

                if (data->hits[i][j] != 0) {
                    data->flag_f3 = data->hits[i][j]->flag;
                }
            }
        }
    }

    if (data->count > 1) {
        f32 inv_count = 1.0f / (f32)data->count;

        data->acc_vec1.x *= inv_count;
        data->acc_vec1.y *= inv_count;
        data->acc_vec1.z *= inv_count;
        data->acc_vec1.w *= inv_count;

        data->acc_vec0.x *= inv_count;
        data->acc_vec0.y *= inv_count;
        data->acc_vec0.z *= inv_count;
        data->acc_vec0.w *= inv_count;
    }
}
