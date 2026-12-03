#include "ps2types.h"

extern void car_engine_init_curve(void *car, void *engine_out, void *params); /* func_00136440 */

/*
 * car_init_engine (@orig func_00144D00)
 *
 * Packages engine curve pointer, effective wheel radius (bounds+0x34 + +0x44),
 * and final drive ratio (tune+0x28), then initializes car->engine (+0x74).
 */
void car_init_engine(u8 *car, u32 curve_data, u8 *tune)
{
    struct {
        u32 curve_ptr;
        f32 wheel_radius;
        f32 drive_ratio;
    } params;

    u8 *mesh = *(u8 **)(car + 0x14);
    u8 *wheel_bounds = *(u8 **)(mesh + 0x510);

    params.curve_ptr = curve_data;
    params.wheel_radius = *(f32 *)(wheel_bounds + 0x34) + *(f32 *)(wheel_bounds + 0x44);
    params.drive_ratio = *(f32 *)(tune + 0x28);

    car_engine_init_curve(car, car + 0x74, &params);
}
