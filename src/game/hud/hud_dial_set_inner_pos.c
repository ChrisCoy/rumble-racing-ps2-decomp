/* @orig func_001D5750 0x001D5750 */
#include "ps2types.h"

/**
 * Stores the inner HUD dial position at +0x5F4 (x) and +0x5F8 (y + 0.002f).
 *
 * @orig func_001D5750
 */
void hud_dial_set_inner_pos(u8 *dial, f32 x, f32 y)
{
    *(f32 *)(dial + 0x5f4) = x;
    *(f32 *)(dial + 0x5f8) = 0.002f + y;
}
