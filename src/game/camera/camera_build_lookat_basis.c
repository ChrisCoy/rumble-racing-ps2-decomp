#include "ps2types.h"

/*
 * Builds an orthonormal (right, up, forward) 3x3 look-at basis in `mat`
 * pointing from `eye` to `target` (skipped if |target - eye| <= 0.1f).
 */
void camera_build_lookat_basis(const f32 *eye, const f32 *target, f32 *mat)
{
    f32 dx = target[0] - eye[0];
    f32 dy = target[1] - eye[1];
    f32 dz = target[2] - eye[2];
    f32 dw = target[3] - eye[3];
    f32 lsq = ((dz * dz) + (dx * dx + dy * dy)) + dw * dw;
    f32 len = ps2_sqrtf(lsq);
    union { u32 u; f32 f; } eps, lim;
    f32 inv, yabs;
    f32 *right = mat;
    f32 *up = mat + 4;
    f32 *fwd = mat + 8;

    eps.u = 0x3dcccccdU; /* 0.1f */
    if (len <= eps.f) {
        return;
    }

    inv = ps2_rsqrtf_rz(((dx * dx + dy * dy) + dz * dz) + dw * dw);
    fwd[0] = dx * inv;
    fwd[1] = dy * inv;
    fwd[2] = dz * inv;
    fwd[3] = dw * inv;

    yabs = (fwd[1] < 0.0f) ? -fwd[1] : fwd[1];
    lim.u = 0x3f7ae148u; /* 0.98f */
    if (yabs < lim.f) {
        f32 rx = fwd[2];
        f32 rz = -fwd[0];
        f32 rinv = ps2_rsqrtf_rz(((rx * rx + 0.0f) + rz * rz) + 0.0f);
        right[0] = rx * rinv;
        right[1] = 0.0f * rinv;
        right[2] = rz * rinv;
        right[3] = 0.0f * rinv;
    }

    up[0] = fwd[1] * right[2] - fwd[2] * right[1];
    up[1] = fwd[2] * right[0] - fwd[0] * right[2];
    up[2] = fwd[0] * right[1] - fwd[1] * right[0];
    up[3] = 0.0f;
}
