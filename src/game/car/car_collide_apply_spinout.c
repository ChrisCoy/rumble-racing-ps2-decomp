/* @orig func_00141370 0x00141370 */
#include "ps2types.h"

/**
 * Applies a yaw spinout angular velocity impulse to `car0` after a collision
 * with opponent `car1` (skipped if same team or car0 has flags 0x200C),
 * sets spinout timer (+0x9F0 = -2.0f) and flags (+0x9F4 |= 0x400, +0x1C |= 0x20000000).
 *
 * @orig func_00141370
 */
void car_collide_apply_spinout(f32 strength, u8 *car0, u8 *car1, u32 flags)
{
    u8 *susp = *(u8 **)(car0 + 0x10);
    f32 ratio = *(f32 *)(susp + 0x150) / *(f32 *)(susp + 0x24);
    u8 *c0_info = *(u8 **)(car0 + 0xa08);
    u8 *c1_info = *(u8 **)(car1 + 0xa08);
    u8 *body;
    f32 *up_axis;
    f32 *ang_vel;
    f32 scale;
    union { u32 u; f32 f; } sign_pi_16;

    if (c0_info[0xc8] == c1_info[0xc8]) {
        return;
    }
    if ((*(u32 *)(car0 + 0x9f4) & 0x200cu) != 0u) {
        return;
    }
    if (ratio >= 0.0f) {
        if (ratio < 0.25f) {
            ratio = 0.25f;
        }
    } else {
        if (ratio > -0.25f) {
            ratio = -0.25f;
        }
    }
    ratio = ratio * strength;
    sign_pi_16.u = (flags & 4u) ? 0x3e490fdbu : 0xbe490fdbu;
    scale = sign_pi_16.f * ratio;

    body = *(u8 **)(car0 + 0x0c);
    up_axis = (f32 *)(body + 0xb0);
    ang_vel = (f32 *)(body + 0x80);
    ang_vel[0] = (up_axis[0] * scale) + ang_vel[0];
    ang_vel[1] = (up_axis[1] * scale) + ang_vel[1];
    ang_vel[2] = (up_axis[2] * scale) + ang_vel[2];
    ang_vel[3] = (up_axis[3] * scale) + ang_vel[3];

    *(f32 *)(car0 + 0x9f0) = -2.0f;
    *(u32 *)(car0 + 0x9f4) |= 0x400u;
    *(u32 *)(car0 + 0x1c) |= 0x20000000u;
}
