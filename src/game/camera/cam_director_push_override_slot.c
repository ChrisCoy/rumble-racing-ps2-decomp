#include "ps2types.h"

/* Sibling-call tail jump matches the original frameless j cam_rig_reset. */
#pragma GCC optimize ("optimize-sibling-calls")

#define CAM_OVERRIDE_SLOT 8

struct CamSlotEntry {
    u32 rigs[11];
    volatile s32 active_slot;
};

extern u32 D_000004E0[];
extern struct CamSlotEntry D_000004F0[];
extern void cam_rig_reset(u32 rig, s32 player_idx); /* func_00157B00 */

/*
 * cam_director_push_override_slot (@orig func_0015C9D0)
 *
 * Saves the player's current camera slot into D_000004E0[player_idx], switches
 * to override slot 8, and tail-calls cam_rig_reset.
 */
void cam_director_push_override_slot(s32 player_idx)
{
    struct CamSlotEntry *entry = &D_000004F0[player_idx];
    D_000004E0[player_idx] = entry->active_slot;
    entry->active_slot = CAM_OVERRIDE_SLOT;
    cam_rig_reset(entry->rigs[entry->active_slot], player_idx);
}
