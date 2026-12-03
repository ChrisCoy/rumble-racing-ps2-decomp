#include "ps2types.h"

/*
 * fx_burst_sys_init (@orig func_001A9E50)
 *
 * Resets the active burst FX list head at gp+0x1AC4 (D_001F31B4) to NULL.
 */
void fx_burst_sys_init(void)
{
    GP32(0x1ac4) = 0;
}
