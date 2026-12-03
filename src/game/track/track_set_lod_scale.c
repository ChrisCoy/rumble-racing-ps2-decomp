#include "ps2types.h"

/*
 * track_set_lod_scale (@orig func_00161D80)
 *
 * Stores the track draw-distance / LOD threshold float into gp+0x5EC (D_001F1CDC).
 */
void track_set_lod_scale(f32 scale)
{
    GPF32(0x5ec) = scale;
}
