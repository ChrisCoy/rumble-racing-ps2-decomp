#include "ps2types.h"

/*
 * phys_box_transform_corners (@orig func_0014DEB0)
 *
 * Transforms both 4-corner local-space sets of a box collider (+0x210, +0x250)
 * by world matrix `mat` into world-space buffers (+0x290, +0x2D0).
 */
void phys_box_transform_corners(u8 *collider, const f32 *mat)
{
    ps2_vmul_mat4x4((f32 *)(collider + 0x290), mat, (const f32 *)(collider + 0x210));
    ps2_vmul_mat4x4((f32 *)(collider + 0x2d0), mat, (const f32 *)(collider + 0x250));
}
