/* @orig func_001B8620 0x001B8620 */
#include "ps2types.h"

extern f32 D_001DD8A0[];

/* Sets the per-frame reciprocal time step (1.0f / divisor) for an MPEG player instance. */
void mpeg_player_set_fps_div(s32 player, s32 divisor) {
    *(f32 *)((u32)D_001DD8A0 + player) = 1.0f / (f32)divisor;
}
