/* @orig func_0015F6F0 0x0015F6F0 */
#include "ps2types.h"

/**
 * Marks a car's skidmark state for reset (+0x90 = 1) so active strips break
 * cleanly on respawn.
 *
 * @orig func_0015F6F0
 */
void skidmark_mark_reset(void *skidmark)
{
    *((u8 *)skidmark + 0x90) = 1;
}
