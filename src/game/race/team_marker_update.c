/* @orig func_001CD160 0x001CD160 */
#include "ps2types.h"

extern u8 *D_001EDAF0;

/* Advances the team marker rotation phase (+0x160) by dt * (1/250). */
void team_marker_update(s32 dt)
{
    f32 *phase = (f32 *)(D_001EDAF0 + 0x160);
    *phase = *phase + (f32)dt * 0.0039999997f;
}
