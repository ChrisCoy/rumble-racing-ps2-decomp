/* @orig func_00181780 0x00181780 */
#include "ps2types.h"

extern void math_euler_to_matrix(f32 rx, f32 ry, f32 rz, void *out);

/**
 * Rotates a time-bonus pickup actor's angle (+0xF8) at PI/2 rad/s and updates
 * its orientation matrix at +0x10.
 *
 * @orig func_00181780
 */
void actor_timebonus_update(u8 *pickup, s32 dt_ticks)
{
    f32 angle = *(f32 *)(pickup + 0xf8) + ((f32)dt_ticks / 1200.0f) * 1.5707964f;
    *(f32 *)(pickup + 0xf8) = angle;
    math_euler_to_matrix(angle, 0.0f, 0.0f, pickup + 0x10);
}
