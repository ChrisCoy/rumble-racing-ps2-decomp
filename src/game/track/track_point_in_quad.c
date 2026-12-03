/* @orig func_001623A0 0x001623A0 */
#include "ps2types.h"

/**
 * track_point_in_quad - 2D XZ point-in-quad/triangle test against a track collision polygon.
 *
 * Returns 0 if outside, 1 if inside triangle (v0, v1, v3), or 2 if inside triangle (v1, v2, v3).
 * Caller: track_query_ground.
 * @orig func_001623A0
 */

static inline s32 f32_sign_bits(f32 v)
{
    union { f32 f; s32 i; } u;
    u.f = v;
    return u.i;
}

s32 track_point_in_quad(const u16 *poly, const u8 *verts, const f32 *pos)
{
    const f32 *v0 = (const f32 *)(verts + ((u32)poly[0] << 4));
    const f32 *v1 = (const f32 *)(verts + ((u32)poly[1] << 4));
    const f32 *v2 = (const f32 *)(verts + ((u32)poly[2] << 4));
    const f32 *v3 = (const f32 *)(verts + ((u32)poly[3] << 4));
    f32 dx_p1 = pos[0] - v1[0], dz_p1 = pos[2] - v1[2];
    f32 dx_31 = v3[0] - v1[0], dz_31 = v3[2] - v1[2];
    f32 c15 = dx_31 * dz_p1 - dx_p1 * dz_31;

    if (f32_sign_bits(c15) > 0) {
        if (v2 == v3) {
            return 0;
        }
        {
            f32 dx_21 = v2[0] - v1[0], dz_21 = v2[2] - v1[2];
            f32 c16 = dx_21 * dz_p1 - dx_p1 * dz_21;
            if (f32_sign_bits(c16) > 0) {
                return 0;
            }
            {
                f32 dx_32 = v3[0] - v2[0], dz_32 = v3[2] - v2[2];
                f32 dx_p2 = pos[0] - v2[0], dz_p2 = pos[2] - v2[2];
                f32 c17 = dx_32 * dz_p2 - dx_p2 * dz_32;
                if (f32_sign_bits(c17) > 0) {
                    return 0;
                }
            }
            return 2;
        }
    } else {
        f32 dx_10 = v1[0] - v0[0], dz_10 = v1[2] - v0[2];
        f32 dx_p0 = pos[0] - v0[0], dz_p0 = pos[2] - v0[2];
        f32 c18 = dx_10 * dz_p0 - dx_p0 * dz_10;
        if (f32_sign_bits(c18) > 0) {
            return 0;
        }
        {
            f32 dx_03 = v0[0] - v3[0], dz_03 = v0[2] - v3[2];
            f32 dx_p3 = pos[0] - v3[0], dz_p3 = pos[2] - v3[2];
            f32 c19 = dx_03 * dz_p3 - dx_p3 * dz_03;
            if (f32_sign_bits(c19) <= 0) {
                return 1;
            }
        }
        return 0;
    }
}
