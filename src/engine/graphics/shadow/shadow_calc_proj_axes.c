/* @orig func_001CDD20 0x001CDD20 */
#include "ps2types.h"

/* Projects scaled 3x3 matrix columns onto the XZ plane and outputs dominant unit axis and inverse extents. */
void shadow_calc_proj_axes(const f32 *mtx, const f32 *extents, f32 *out_dx, f32 *out_dz, f32 *out_inv_sec, f32 *out_inv_dom, f32 scale)
{
    f32 c0x = mtx[0] * extents[0], c0z = mtx[2] * extents[0];
    f32 c1x = mtx[4] * extents[1], c1z = mtx[6] * extents[1];
    f32 c2x = mtx[8] * extents[2], c2z = mtx[10] * extents[2];
    f32 l0 = c0x * c0x + c0z * c0z;
    f32 l1 = c1z * c1z + c1x * c1x;
    f32 l2 = c2z * c2z + c2x * c2x;

    if (!(l0 < l1) && !(l0 <= l2)) {
        f32 inv = ps2_rsqrtf_rz(l0);
        f32 second = (l1 <= l2) ? l2 : l1;
        *out_dx = c0x * inv;
        *out_dz = c0z * inv;
        *out_inv_dom = scale * inv;
        *out_inv_sec = ps2_rsqrt_div_rz(scale, second);
    } else if (!(l1 <= l2)) {
        f32 inv = ps2_rsqrtf_rz(l1);
        f32 second = (l0 <= l2) ? l2 : l0;
        *out_dx = c1x * inv;
        *out_dz = c1z * inv;
        *out_inv_dom = scale * inv;
        *out_inv_sec = ps2_rsqrt_div_rz(scale, second);
    } else {
        f32 inv = ps2_rsqrtf_rz(l2);
        f32 second = (l0 <= l1) ? l1 : l0;
        *out_dx = c2x * inv;
        *out_dz = c2z * inv;
        *out_inv_dom = scale * inv;
        *out_inv_sec = ps2_rsqrt_div_rz(scale, second);
    }
}
