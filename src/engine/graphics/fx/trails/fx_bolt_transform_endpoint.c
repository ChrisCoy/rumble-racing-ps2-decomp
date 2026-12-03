/* @orig func_001AA4F0 0x001AA4F0 */
#include "ps2types.h"

/*
 * func_001AA4F0 (0x001AA4F0)
 *
 * Vector / matrix transform operation based on mode field (param_1[8] / offset 0x20).
 * Disassembly shows VU0/COP2 instructions decoded as byte sequences/bbit:
 *   - lqc2 (d8...), sqc2 (f8...), vadd (4bea4aa8: vadd.xyzw vf10, vf10, vf10)
 *   - vmulax, vmadday, vmaddaz, vmaddw (matrix multiply)
 * Default/mode 0 copies vector from param_2 to param_3.
 * Finally sets param_3[3] (offset 0xC, w component) to 1.0f (0x3F800000).
 */

typedef struct Matrix4x4 {
    f32 m[4][4];
} Matrix4x4;

typedef struct Node {
    Matrix4x4 *matrix;
    u8 pad4[12];
    f32 offset[4];  /* offset 0x10 */
    u32 mode;       /* offset 0x20 */
} Node;

void fx_bolt_transform_endpoint(Node *node, f32 *in_vec, f32 *out_vec)
{
    u32 mode = node->mode;

    if (mode == 3) {
        out_vec[0] = node->offset[0] + in_vec[0];
        out_vec[1] = node->offset[1] + in_vec[1];
        out_vec[2] = node->offset[2] + in_vec[2];
        out_vec[3] = node->offset[3] + in_vec[3];
    } else if (mode == 2) {
        f32 temp[4];
        Matrix4x4 *mat;

        temp[0] = node->offset[0] + in_vec[0];
        temp[1] = node->offset[1] + in_vec[1];
        temp[2] = node->offset[2] + in_vec[2];
        temp[3] = node->offset[3] + in_vec[3];

        mat = node->matrix;
        out_vec[0] = mat->m[0][0] * temp[0] + mat->m[1][0] * temp[1] + mat->m[2][0] * temp[2] + mat->m[3][0] * temp[3];
        out_vec[1] = mat->m[0][1] * temp[0] + mat->m[1][1] * temp[1] + mat->m[2][1] * temp[2] + mat->m[3][1] * temp[3];
        out_vec[2] = mat->m[0][2] * temp[0] + mat->m[1][2] * temp[1] + mat->m[2][2] * temp[2] + mat->m[3][2] * temp[3];
        out_vec[3] = mat->m[0][3] * temp[0] + mat->m[1][3] * temp[1] + mat->m[2][3] * temp[2] + mat->m[3][3] * temp[3];
    } else if (mode == 1) {
        if (node->matrix == NULL) {
            out_vec[0] = node->offset[0] + in_vec[0];
            out_vec[1] = node->offset[1] + in_vec[1];
            out_vec[2] = node->offset[2] + in_vec[2];
            out_vec[3] = node->offset[3] + in_vec[3];
        } else {
            f32 *extra_vec = (f32 *)((u8 *)node->matrix + 0x30);
            out_vec[0] = extra_vec[0] + node->offset[0];
            out_vec[1] = extra_vec[1] + node->offset[1];
            out_vec[2] = extra_vec[2] + node->offset[2];
            out_vec[3] = extra_vec[3] + node->offset[3];

            out_vec[0] = out_vec[0] + in_vec[0];
            out_vec[1] = out_vec[1] + in_vec[1];
            out_vec[2] = out_vec[2] + in_vec[2];
            out_vec[3] = out_vec[3] + in_vec[3];
        }
    } else {
        out_vec[0] = in_vec[0];
        out_vec[1] = in_vec[1];
        out_vec[2] = in_vec[2];
        out_vec[3] = in_vec[3];
    }

    out_vec[3] = 1.0f;
}
