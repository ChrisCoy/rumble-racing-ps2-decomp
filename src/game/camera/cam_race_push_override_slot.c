#include "ps2types.h"

/* Sibling-call tail jump matches the original frameless j cam_rig_reset. */
#pragma GCC optimize ("optimize-sibling-calls")

#define CAM_RACE_OVERRIDE_SLOT 1

struct CamRaceSlotEntry {
    u32 rigs[11];
    volatile u32 active_slot;
};

extern struct CamRaceSlotEntry D_001F1C40[];
extern u32 D_001F1BD8[];
extern void cam_rig_reset(u32 rig, s32 player_idx); /* func_00157B00 */

/*
 * cam_race_push_override_slot (@orig func_0015C140)
 *
 * Saves the player's current race camera slot into D_001F1BD8[player_idx],
 * switches to override slot 1, and tail-calls cam_rig_reset.
 */
void cam_race_push_override_slot(s32 player_idx)
{
    struct CamRaceSlotEntry *entry = &D_001F1C40[player_idx];
    D_001F1BD8[player_idx] = entry->active_slot;
    entry->active_slot = CAM_RACE_OVERRIDE_SLOT;
    cam_rig_reset(entry->rigs[entry->active_slot], player_idx);
}
