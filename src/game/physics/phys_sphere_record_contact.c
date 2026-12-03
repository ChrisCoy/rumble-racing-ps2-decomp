#include "ps2types.h"

/*
 * phys_sphere_record_contact (@orig func_0014D800)
 *
 * If `dist < radius`, writes a sphere contact record into `contact`:
 *   +0x00: local contact point (-radius * normal)
 *   +0x10: contact normal
 *   +0x20: active flag = 1
 *   +0x24: penetration depth (radius - dist)
 * Returns 1 on contact, 0 otherwise.
 */
s32 phys_sphere_record_contact(f32 dist, f32 radius, u8 *contact, const f32 *normal)
{
    if (dist < radius) {
        f32 neg_r = -radius;
        f32 *pt = (f32 *)contact;
        u32 *n_dst = (u32 *)(contact + 0x10);
        const u32 *n_src = (const u32 *)normal;

        pt[0] = normal[0] * neg_r;
        pt[1] = normal[1] * neg_r;
        pt[2] = normal[2] * neg_r;
        pt[3] = normal[3] * neg_r;
        n_dst[0] = n_src[0]; n_dst[1] = n_src[1]; n_dst[2] = n_src[2]; n_dst[3] = n_src[3];
        *(f32 *)(contact + 0x24) = radius - dist;
        *(s16 *)(contact + 0x20) = 1;
        return 1;
    }
    return 0;
}
