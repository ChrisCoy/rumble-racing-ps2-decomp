/* @orig func_0016D660 0x0016D660 */
#include "ps2types.h"

/* Clears the actor spatial-hash sector bucket table pointer ($gp+0xF10) on mode init. */
void actor_grid_init(void)
{
    GP32(0xf10) = 0;
}
