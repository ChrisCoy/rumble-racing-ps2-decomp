/* @orig func_00154D10 0x00154D10 */
#include "ps2types.h"
#include "game/camera.h"

static inline void vu0_mul_mat4x4_v4(f32 *dst, const f32 *mat, const f32 *v) {
    ps2_vmul_mat4x4_v4(dst, mat, v);
}

/**
 * camera_project_point - project one 3D point through cam->mvp_matrix (+0x00) to GS screen space.
 *
 * Defaults `cam` to g_camera ($gp+0x3B0) when NULL. Writes {x, y, z, inv_w, clipped} to `out_vec`
 * and returns the clipped flag (1 = behind near_limit or outside [1024, 3072], 0 = visible).
 * Caller: func_001AA990.
 * @orig func_00154D10
 */
s32 camera_project_point(Camera *cam, f32 *in_vec, f32 *out_vec)
{
    f32 temp[4] __attribute__((aligned(16)));
    f32 inv_w;

    if (cam == NULL) {
        cam = (Camera *)GP32(0x3B0);
    }

    vu0_mul_mat4x4_v4(temp, (const f32 *)cam->mvp_matrix, in_vec);

    if (temp[3] < cam->near_limit) {
        *(s32 *)&out_vec[4] = 1;
        return *(s32 *)&out_vec[4];
    }

    inv_w = 1.0f / temp[3];
    out_vec[3] = inv_w;
    out_vec[0] = inv_w * temp[0];
    out_vec[1] = inv_w * temp[1];
    out_vec[2] = inv_w * temp[2];

    if (out_vec[0] < 1024.0f || out_vec[0] > 3072.0f ||
        out_vec[1] < 1024.0f || out_vec[1] > 3072.0f) {
        *(s32 *)&out_vec[4] = 1;
    } else {
        *(s32 *)&out_vec[4] = 0;
    }

    return *(s32 *)&out_vec[4];
}
