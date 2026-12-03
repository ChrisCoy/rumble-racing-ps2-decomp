/* @orig func_001498E0 0x001498E0 */
#include "ps2types.h"

/* Rodrigues axis-angle rotation of 3x3 orientation matrix `mat` by rotation vector `w` (angle = |w|). */
void math_mat3_rotate_vec(f32 *mat, const f32 *w) {
    f32 len = ps2_sqrtf((w[2] * w[2] + (w[1] * w[1] + w[0] * w[0])) + w[3] * w[3]);
    union { u32 u; f32 f; } eps;
    f32 inv_len;
    f32 dots[3];
    const f32 *trig;
    s32 ang_idx;
    f32 sin_a, cos_a, neg_inv;
    s32 idx[3];
    s32 k;

    eps.u = 0x39a4b5beu;
    if (((len < 0.0f) ? -len : len) < eps.f) {
        return;
    }

    inv_len = 1.0f / len;
    dots[0] = inv_len * ((mat[0] * w[0] + mat[1] * w[1]) + mat[2]  * w[2]);
    dots[1] = inv_len * ((mat[4] * w[0] + mat[5] * w[1]) + mat[6]  * w[2]);
    dots[2] = inv_len * ((mat[8] * w[0] + mat[9] * w[1]) + mat[10] * w[2]);

    trig = (const f32 *)GP32(0x954);
    ang_idx = (s32)(2607.5945f * len);
    sin_a = trig[ang_idx & 0x3fff];
    cos_a = trig[(ang_idx + 0x1000) & 0x3fff];

    {
        f32 a0 = (dots[0] < 0.0f) ? -dots[0] : dots[0];
        f32 a1 = (dots[1] < 0.0f) ? -dots[1] : dots[1];
        f32 a2 = (dots[2] < 0.0f) ? -dots[2] : dots[2];
        if (a0 < a1) {
            if (a1 < a2) { idx[0] = 0; idx[1] = 1; idx[2] = 2; }
            else         { idx[0] = 2; idx[1] = 0; idx[2] = 1; }
        } else {
            if (a0 < a2) { idx[0] = 0; idx[1] = 1; idx[2] = 2; }
            else         { idx[0] = 1; idx[1] = 2; idx[2] = 0; }
        }
    }

    neg_inv = -inv_len;
    for (k = 0; k < 2; k++) {
        s32 a = idx[k];
        f32 *row = mat + a * 4;
        f32 d = dots[a];
        f32 proj[4], perp[4], cr[4];
        f32 lsq, inv;
        s32 j;

        for (j = 0; j < 4; j++) {
            proj[j] = (w[j] * d) * inv_len;
            perp[j] = row[j] - proj[j];
        }
        cr[0] = (perp[1] * w[2] - perp[2] * w[1]) * neg_inv;
        cr[1] = (perp[2] * w[0] - perp[0] * w[2]) * neg_inv;
        cr[2] = (perp[0] * w[1] - perp[1] * w[0]) * neg_inv;
        cr[3] = 0.0f * neg_inv;

        for (j = 0; j < 4; j++) {
            row[j] = (perp[j] * cos_a + cr[j] * sin_a) + proj[j];
        }

        lsq = ((row[0] * row[0] + row[1] * row[1]) + row[2] * row[2]) + row[3] * row[3];
        inv = ps2_rsqrt_div_rz(1.0f, lsq);
        for (j = 0; j < 4; j++) {
            row[j] *= inv;
        }
    }

    ps2_vcross_norm(mat + idx[2] * 4, mat + idx[0] * 4, mat + idx[1] * 4);
}
