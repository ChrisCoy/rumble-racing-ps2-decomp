#include "ps2types.h"

#define VIF_CMD_MSCNT 0x17000000

/*
 * particle_shape_end (@orig func_001B76F0)
 *
 * Appends a VIF1 MSCNT command + 2 NOP words to terminate a prebuilt particle
 * shape packet.
 */
void particle_shape_end(u32 *out)
{
    out[0] = VIF_CMD_MSCNT;
    out[1] = 0;
    out[2] = 0;
}
