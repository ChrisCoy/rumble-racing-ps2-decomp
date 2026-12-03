/* @orig func_001D7BB0 0x001D7BB0 */
#include "ps2types.h"

/* Sibling-call tail jump matches the original frameless j fx_wave_clear_all. */
#pragma GCC optimize ("optimize-sibling-calls")

extern void fx_wave_clear_all(void); /* func_001D7B50 */

/*
 * fx_wave_sys_shutdown (@orig func_001D7BB0)
 *
 * Shuts down the wave FX subsystem by freeing all active instances.
 */
void fx_wave_sys_shutdown(void)
{
    fx_wave_clear_all();
}
