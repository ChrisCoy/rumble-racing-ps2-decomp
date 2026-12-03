#include "ps2types.h"

extern f32 D_000005E4; /* current env-pass rotation angle */
extern f32 D_000005E8; /* per-frame env-pass rotation speed */

/*
 * track_env_step_angle (@orig func_00161D90)
 *
 * Advances the track skybox/env-pass rotation angle by one frame step.
 */
void track_env_step_angle(void)
{
    D_000005E4 += D_000005E8;
}
