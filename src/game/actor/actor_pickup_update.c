/* @orig func_001812A0 0x001812A0 */
#include "ps2types.h"

extern void math_euler_to_matrix(f32 rx, f32 ry, f32 rz, void *out_matrix);
extern void car_fx_orbit_step(f32 dt, void *pickup);

/**
 * Advances rotation angles of a powerup pickup actor's outer (+0x10) and inner
 * (+0x110) meshes from `dt_ticks` (1/1200 s per tick) and steps its orbit FX.
 *
 * @orig func_001812A0
 */
void actor_pickup_update(u8 *pickup, s32 dt_ticks)
{
    f32 dt = (f32)dt_ticks * 0.00083333335f; /* 1.0f / 1200.0f */

    *(f32 *)(pickup + 0xF4)  += dt * 1.5707964f;  /* PI / 2 */
    *(f32 *)(pickup + 0x1A8) += dt * 14.639822f;
    *(f32 *)(pickup + 0x1A0) += dt * 1.8849558f;
    *(f32 *)(pickup + 0x1A4) += dt * 1.2566371f;

    math_euler_to_matrix(*(f32 *)(pickup + 0xF4), 0.0f, 0.0f, pickup + 0x10);
    math_euler_to_matrix(*(f32 *)(pickup + 0x1A4), *(f32 *)(pickup + 0x1A0), *(f32 *)(pickup + 0x1A8), pickup + 0x110);
    car_fx_orbit_step(dt, pickup);
}
