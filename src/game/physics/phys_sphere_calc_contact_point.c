/* @orig func_0014D6E0 0x0014D6E0 */
#include "ps2types.h"

/**
 * Computes the contact offset vector on a sphere surface given radius, height,
 * cosine angle, surface normal, and reference axis, writing the 4-float offset
 * to `out_offset` and returning the signed penetration distance along `normal`.
 *
 * @orig func_0014D6E0
 */
f32 phys_sphere_calc_contact_point(f32 radius, f32 height, f32 cos_angle, const f32 *normal, const f32 *axis, f32 *out_offset)
{
    f32 d0 = axis[0] - normal[0] * cos_angle;
    f32 d1 = axis[1] - normal[1] * cos_angle;
    f32 d2 = axis[2] - normal[2] * cos_angle;
    f32 d3 = axis[3] - normal[3] * cos_angle;
    f32 inv_len = ps2_rsqrtf_rz(((d0 * d0 + d1 * d1) + d2 * d2) + d3 * d3);
    f32 neg_sin = -ps2_sqrtf(1.0f - cos_angle * cos_angle);
    f32 dir0, dir1, dir2, dir3;
    f32 rel0, rel1, rel2;
    f32 neg_height = -height;

    dir0 = (d0 * inv_len) * cos_angle + normal[0] * neg_sin;
    dir1 = (d1 * inv_len) * cos_angle + normal[1] * neg_sin;
    dir2 = (d2 * inv_len) * cos_angle + normal[2] * neg_sin;
    dir3 = (d3 * inv_len) * cos_angle + normal[3] * neg_sin;

    out_offset[0] = dir0 * radius;
    out_offset[1] = dir1 * radius;
    out_offset[2] = dir2 * radius;
    out_offset[3] = dir3 * radius;

    rel0 = normal[0] * neg_height - out_offset[0];
    rel1 = normal[1] * neg_height - out_offset[1];
    rel2 = normal[2] * neg_height - out_offset[2];
    return (rel0 * normal[0] + rel1 * normal[1]) + rel2 * normal[2];
}
