/* @orig func_00172640 0x00172640 */
#include "ps2types.h"

/*
 * Steps a particle's 3D vector at offset +0x2c by (dx, dy, dz), clamping each
 * axis to (target_x, target_y, target_z). Returns the number of axes that have
 * not yet reached their target.
 */
u8 fx_particle_step_vec3_clamp(u8 *particle, f32 dx, f32 dy, f32 dz, f32 target_x, f32 target_y, f32 target_z)
{
    u8 active_axes = 3;

    if (dx > 0.0f) {
        f32 next_x = *(f32 *)(particle + 0x2c) + dx;
        if (next_x >= target_x) {
            active_axes--;
            *(f32 *)(particle + 0x2c) = target_x;
        } else {
            *(f32 *)(particle + 0x2c) = next_x;
        }
    } else if (dx < 0.0f) {
        f32 next_x = *(f32 *)(particle + 0x2c) + dx;
        if (next_x <= target_x) {
            active_axes--;
            *(f32 *)(particle + 0x2c) = target_x;
        } else {
            *(f32 *)(particle + 0x2c) = next_x;
        }
    } else {
        active_axes--;
    }

    if (dy > 0.0f) {
        f32 next_y = *(f32 *)(particle + 0x30) + dy;
        if (next_y >= target_y) {
            active_axes--;
            *(f32 *)(particle + 0x30) = target_y;
        } else {
            *(f32 *)(particle + 0x30) = next_y;
        }
    } else if (dy < 0.0f) {
        f32 next_y = *(f32 *)(particle + 0x30) + dy;
        if (next_y <= target_y) {
            active_axes--;
            *(f32 *)(particle + 0x30) = target_y;
        } else {
            *(f32 *)(particle + 0x30) = next_y;
        }
    } else {
        active_axes--;
    }

    if (dz > 0.0f) {
        f32 next_z = *(f32 *)(particle + 0x34) + dz;
        if (next_z >= target_z) {
            active_axes--;
            *(f32 *)(particle + 0x34) = target_z;
        } else {
            *(f32 *)(particle + 0x34) = next_z;
        }
    } else if (dz < 0.0f) {
        f32 next_z = *(f32 *)(particle + 0x34) + dz;
        if (next_z <= target_z) {
            active_axes--;
            *(f32 *)(particle + 0x34) = target_z;
        } else {
            *(f32 *)(particle + 0x34) = next_z;
        }
    } else {
        active_axes--;
    }

    return active_axes;
}
