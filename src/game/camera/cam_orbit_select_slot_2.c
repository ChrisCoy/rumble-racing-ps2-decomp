/* @orig func_0015A5E0 0x0015A5E0 */
#include "ps2types.h"

extern void cam_director_select_slot(s32 player_idx, s32 slot);

/**
 * Selects camera slot 2 for `player_idx` via cam_director_select_slot.
 *
 * @orig func_0015A5E0
 */
void cam_orbit_select_slot_2(s32 player_idx)
{
    cam_director_select_slot(player_idx, 2);
}
