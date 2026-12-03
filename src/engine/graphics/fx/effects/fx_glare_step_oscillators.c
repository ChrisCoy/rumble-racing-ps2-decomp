/* @orig func_001BB880 0x001BB880 */
#include "ps2types.h"

struct GlareOscillator {
    f32 pos;
    f32 vel;
};

#define GLARE_OSC_ARRAY ((struct GlareOscillator *)(ps2_gp - 0x3F60))

/**
 * Steps 11 ping-pong oscillators `(pos, vel)` at `gp-0x3F60`, reflecting
 * velocity whenever the next position leaves `[0.0, 1.0]`.
 *
 * @orig func_001BB880
 */
void fx_glare_step_oscillators(void)
{
    s32 i;

    for (i = 0; i < 11; i++) {
        f32 next = GLARE_OSC_ARRAY[i].pos + GLARE_OSC_ARRAY[i].vel;
        if (next >= 1.0f || next <= 0.0f) {
            GLARE_OSC_ARRAY[i].vel = -GLARE_OSC_ARRAY[i].vel;
        }
        GLARE_OSC_ARRAY[i].pos += GLARE_OSC_ARRAY[i].vel;
    }
}
