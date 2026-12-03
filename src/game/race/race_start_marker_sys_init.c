#include "ps2types.h"

extern s32 D_001F27D8;

/*
 * race_start_marker_sys_init (@orig func_0017BA70)
 *
 * Resets the cached start-marker curve index D_001F27D8 to -1.
 */
void race_start_marker_sys_init(void)
{
    D_001F27D8 = -1;
}
