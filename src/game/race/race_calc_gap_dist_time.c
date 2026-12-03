/* @orig func_0017B350 0x0017B350 */
#include "ps2types.h"

extern s32 race_calc_progress_delta(void *car_b, void *car_a);
extern f32 race_units_to_feet(s32 unit_count);

/**
 * Computes the track distance (in feet) and estimated time gap (in seconds)
 * between `car_a` and `car_b` from their progress delta and clamped speeds
 * (45..200 mph, converted to ft/s via 1.4666667f).
 *
 * @orig func_0017B350
 */
void race_calc_gap_dist_time(void *car_a, void *car_b, f32 *out_dist_ft, f32 *out_time_sec)
{
    s32 diff;
    s32 sign;
    s32 abs_diff;
    f32 dist_ft;
    f32 speed_a;
    f32 speed_b;
    f32 avg_speed_fps;

    diff = race_calc_progress_delta(car_b, car_a);
    sign = diff >> 31;
    abs_diff = (diff + sign) ^ sign;
    dist_ft = race_units_to_feet(abs_diff);

    if (out_dist_ft != NULL) {
        *out_dist_ft = dist_ft;
    }

    if (out_time_sec != NULL) {
        speed_a = *(f32 *)((u8 *)car_a + 0xd8) / 0.0750932768f;
        if (speed_a < 45.0f) {
            speed_a = 45.0f;
        } else if (speed_a > 200.0f) {
            speed_a = 200.0f;
        }

        speed_b = *(f32 *)((u8 *)car_b + 0xd8) / 0.0750932768f;
        if (speed_b < 45.0f) {
            speed_b = 45.0f;
        } else if (speed_b > 200.0f) {
            speed_b = 200.0f;
        }

        if (dist_ft <= 0.0f) {
            *(u32 *)out_time_sec = 0;
        } else {
            avg_speed_fps = (speed_a + speed_b) * 0.5f * 1.4666667f;
            *out_time_sec = dist_ft / avg_speed_fps;
        }
    }
}
