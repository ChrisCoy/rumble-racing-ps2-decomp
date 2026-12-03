/* @orig func_001CDD00 0x001CDD00 */
#include "ps2types.h"

/* Initializes the global orbiting-FX list head ($gp+0x3F20) to NULL. */
void fx_orbit_sys_init(void)
{
    GP32(0x3f20) = 0;
}
