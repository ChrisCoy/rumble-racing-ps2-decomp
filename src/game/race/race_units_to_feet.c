/* @orig func_001777B0 0x001777B0 */
#include "ps2types.h"

/**
 * Converts a track progress count (in 5-meter units) to feet, returning 1.0f
 * when `unit_count` is zero.
 *
 * @orig func_001777B0
 */
f32 race_units_to_feet(s32 unit_count)
{
    if (unit_count == 0) {
        return 1.0f;
    }
    return 3.2808f * (f32)(unit_count * 5);
}
