#include "ps2types.h"

/*
 * track_env_set_speed (@orig func_00161DB0)
 *
 * Sets the per-frame track env-pass rotation speed at gp+0x5E8 (D_001F1CD8).
 */
void track_env_set_speed(f32 speed)
{
    GPF32(0x5e8) = speed;
}
