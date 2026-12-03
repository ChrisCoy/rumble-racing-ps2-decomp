/* @orig func_001B9AC0 0x001B9AC0 */
#include "ps2types.h"

/* Initializes the global glow/ring FX list head ($gp+0x33D4) to NULL. */
void fx_ring_sys_init(void)
{
    GP32(0x33d4) = 0;
}
