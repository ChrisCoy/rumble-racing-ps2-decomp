#include "ps2types.h"

/*
 * car_mesh_apply_wheel_offset (@orig func_0013E3C0)
 *
 * Copies the 4 base wheel-mount vectors (+0x10..0x4F) to the working buffer
 * (+0x50..0x8F) and widens left/right X offsets by +delta / -delta.
 */
void car_mesh_apply_wheel_offset(u8 *mesh, f32 delta)
{
    const u32 *src = (const u32 *)(mesh + 0x10);
    u32 *dst = (u32 *)(mesh + 0x50);
    s32 i;

    for (i = 0; i < 16; i++) {
        dst[i] = src[i];
    }

    *(f32 *)(mesh + 0x50) += delta;
    *(f32 *)(mesh + 0x70) += delta;
    *(f32 *)(mesh + 0x60) -= delta;
    *(f32 *)(mesh + 0x80) -= delta;
}
