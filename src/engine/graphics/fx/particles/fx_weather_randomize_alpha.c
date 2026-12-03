#include "ps2types.h"

extern s32 math_rand_next_a(void); /* func_00127ED0 */

typedef struct WeatherState {
    u8 pad0[8];
    s32 count;      /* 0x08 */
    u8 padC[4];
    u8 *particles;  /* 0x10: stride 0x80 */
} WeatherState;

/*
 * fx_weather_randomize_alpha (@orig func_001CAB70)
 *
 * Randomizes the alpha/brightness field (+0x2C) of each weather particle in
 * D_001ED9F4 around 176.0f (alternating 30% / 50% jitter depth).
 */
void fx_weather_randomize_alpha(void)
{
    WeatherState *state = (WeatherState *)GP32(-0x3CFC);
    s32 count = state->count;
    u8 *ptr = state->particles;

    while (count > 0) {
        f32 jitter;
        u32 rand_val;
        f32 rand_norm;
        union {
            u32 u;
            f32 f;
        } u;

        if (count & 1) {
            jitter = 0.3f;
        } else {
            jitter = 0.5f;
        }

        rand_val = (u32)math_rand_next_a();
        u.u = (rand_val & 0x007FFFFF) | 0x3F800000;
        rand_norm = u.f - 1.0f;

        *(f32 *)(ptr + 0x2C) = 176.0f * (1.0f - jitter * rand_norm);

        count--;
        ptr += 0x80;
    }
}
