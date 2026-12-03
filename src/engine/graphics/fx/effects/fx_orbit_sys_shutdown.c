/* @orig func_001CDD10 0x001CDD10 */
#include "ps2types.h"
/* Tail-call thunk: keep frameless jump to match original stack depth. */
#pragma GCC optimize ("optimize-sibling-calls")

extern void fx_orbit_clear_all(void);

/* Shuts down the orbiting-FX subsystem by destroying all active groups. */
void fx_orbit_sys_shutdown(void)
{
    fx_orbit_clear_all();
}
