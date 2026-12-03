/* @orig func_001A9E60 0x001A9E60 */
#include "ps2types.h"

/* Sibling-call tail jump matches the original frameless j fx_burst_clear_all. */
#pragma GCC optimize ("optimize-sibling-calls")

extern void fx_burst_clear_all(void); /* func_001A9E00 */

/*
 * fx_burst_sys_shutdown (@orig func_001A9E60)
 *
 * Shuts down the burst FX subsystem by clearing all active instances.
 */
void fx_burst_sys_shutdown(void)
{
    fx_burst_clear_all();
}
