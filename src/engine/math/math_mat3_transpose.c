#include "ps2types.h"

/*
 * math_mat3_transpose (@orig func_00121EB0)
 *
 * Transposes the upper-left 3x3 rotation block of a 4x4 float matrix
 * (stride 4 floats per row) from `src` into `dst`.
 */
void math_mat3_transpose(const f32 *src, f32 *dst)
{
    dst[0] = src[0];
    dst[1] = src[4];
    dst[2] = src[8];

    dst[4] = src[1];
    dst[5] = src[5];
    dst[6] = src[9];

    dst[8] = src[2];
    dst[9] = src[6];
    dst[10] = src[10];
}
