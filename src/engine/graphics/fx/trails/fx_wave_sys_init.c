#include "ps2types.h"

/*
 * fx_wave_sys_init (@orig func_001D7BA0)
 *
 * Resets the active wave FX list head at gp+0x44A0 (D_001F5B90) to NULL.
 */
void fx_wave_sys_init(void)
{
    GP32(0x44a0) = 0;
}
