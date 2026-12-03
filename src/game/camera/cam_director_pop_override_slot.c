#include "ps2types.h"

/* Sibling-call tail jump matches the original frameless j cam_rig_reset. */
#pragma GCC optimize ("optimize-sibling-calls")

struct CamSlotEntry {
    u32 rigs[11];
    s32 active_slot;
};

extern s32 D_000004E0[];
extern struct CamSlotEntry D_000004F0[];
extern void cam_rig_reset(u32 rig, s32 player_idx); /* func_00157B00 */

/*
 * cam_director_pop_override_slot (@orig func_0015CA20)
 *
 * Restores the player's saved camera slot from D_000004E0[player_idx], clears
 * the saved slot to -1, and tail-calls cam_rig_reset.
 */
void cam_director_pop_override_slot(s32 player_idx)
{
    struct CamSlotEntry *entry = &D_000004F0[player_idx];
    s32 *saved_ptr = &D_000004E0[player_idx];
    s32 slot;

    entry->active_slot = *saved_ptr;
    *saved_ptr = -1;
    slot = entry->active_slot;
    cam_rig_reset(entry->rigs[slot], player_idx);
}
