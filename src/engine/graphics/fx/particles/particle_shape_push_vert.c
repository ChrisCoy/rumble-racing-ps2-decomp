#include "ps2types.h"

/*
 * particle_shape_push_vert (@orig func_001B7610)
 *
 * Writes a 3-float vertex + flags word into a prebuilt particle shape VU1
 * packet and returns the advanced cursor (dst + 4).
 */
u32 *particle_shape_push_vert(u32 *dst, const u32 *xyz, u32 flags)
{
    dst[0] = xyz[0];
    dst[1] = xyz[1];
    dst[2] = xyz[2];
    dst[3] = flags;
    return dst + 4;
}
