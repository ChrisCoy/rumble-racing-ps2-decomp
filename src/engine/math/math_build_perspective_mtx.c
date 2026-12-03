#include "ps2types.h"

/*
 * math_build_perspective_mtx (@orig func_00121F00)
 *
 * Builds a 4x4 perspective projection matrix for the given FOV/focal factor,
 * near/far clip planes, and X/Y viewport half-extents.
 */
void math_build_perspective_mtx(f32 *matrix, f32 fov, f32 z_near, f32 z_far, f32 aspect_x, f32 aspect_y)
{
    f32 w = (z_near * aspect_x) / fov;
    f32 h = (z_near * aspect_y) / fov;
    f32 depth = z_far - z_near;

    matrix[0]  = 1.0f; matrix[1]  = 0.0f; matrix[2]  = 0.0f; matrix[3]  = 0.0f;
    matrix[4]  = 0.0f; matrix[5]  = 1.0f; matrix[6]  = 0.0f; matrix[7]  = 0.0f;
    matrix[8]  = 0.0f; matrix[9]  = 0.0f; matrix[10] = 0.0f; matrix[11] = 0.0f;
    matrix[12] = 0.0f; matrix[13] = 0.0f; matrix[14] = 0.0f; matrix[15] = 0.0f;

    matrix[0]  = (2.0f * z_near) / (w + w);
    matrix[5]  = (2.0f * z_near) / (h + h);
    matrix[10] = (z_far + z_near) / depth;
    matrix[11] = 1.0f;
    matrix[14] = (-2.0f * (z_far * z_near)) / depth;
    matrix[15] = 0.0f;
}
