#include "ps2types.h"

/* Clears the physics world flag at D_001F0FF4 ($gp-0x6FC). */
void phys_world_clear_flag(void)
{
    GP32(-0x6fc) = 0;
}
