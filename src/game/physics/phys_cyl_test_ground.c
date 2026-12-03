/* @orig func_0014D0A0 0x0014D0A0 */
#include "ps2types.h"

/**
 * Tests a type-1 cylinder/disc collider against the ground plane and records
 * any contact (normal, offset vector, penetration depth, hit count) into the
 * collider's ground contact slot at +0xD0.
 *
 * @param collider Type-1 collider object.
 * @param pos      World-space position vector (uses pos[1] = Y height).
 * @param unused2  Unused EABI parameter.
 * @param unused3  Unused EABI parameter.
 * @orig func_0014D0A0
 */
void phys_cyl_test_ground(u8 *collider, const f32 *pos, u32 unused2, u32 unused3)
{
    f32 dy, proj, radius;
    u8 *contact = collider + 0xd0;

    (void)unused2;
    (void)unused3;

    *(s16 *)(collider + 0xf0) = 0;
    *(u32 *)(collider + 0xf4) = 0;
    *(u8 *)(collider + 0xf2) = 0;
    *(u32 *)(collider + 0xfc) = 0;
    *(u32 *)(contact + 0x00) = 0; *(u32 *)(contact + 0x04) = 0; *(u32 *)(contact + 0x08) = 0; *(u32 *)(contact + 0x0c) = 0;
    *(u32 *)(contact + 0x10) = 0; *(u32 *)(contact + 0x14) = 0; *(u32 *)(contact + 0x18) = 0; *(u32 *)(contact + 0x1c) = 0;

    dy = pos[1] - *(f32 *)(collider + 0x78);
    proj = dy * *(f32 *)(collider + 0x124);
    radius = *(f32 *)(collider + 0x1a8);
    if (proj < radius) {
        const f32 *ground_normal = (const f32 *)(collider + 0x120);
        const u32 *normal_u32 = (const u32 *)ground_normal;
        u32 *out_normal = (u32 *)(contact + 0x10);
        f32 *out_offset = (f32 *)contact;
        f32 neg_radius;

        *(f32 *)(contact + 0x24) = radius - proj;
        out_normal[0] = normal_u32[0]; out_normal[1] = normal_u32[1]; out_normal[2] = normal_u32[2]; out_normal[3] = normal_u32[3];
        neg_radius = -*(f32 *)(collider + 0x1a8);
        out_offset[0] = ground_normal[0] * neg_radius;
        out_offset[1] = ground_normal[1] * neg_radius;
        out_offset[2] = ground_normal[2] * neg_radius;
        out_offset[3] = ground_normal[3] * neg_radius;
        *(s16 *)(contact + 0x20) = (s16)(*(s16 *)(contact + 0x20) + 1);
    }
}
