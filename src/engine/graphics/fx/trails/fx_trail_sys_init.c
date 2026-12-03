/* @orig func_001AB420 0x001AB420 */
#include "ps2types.h"

/* Initializes the global FX trail list head ($gp+0x1AC8) to NULL. */
void fx_trail_sys_init(void)
{
    GP32(0x1ac8) = 0;
}
