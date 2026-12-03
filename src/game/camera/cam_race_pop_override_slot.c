#include "ps2types.h"

/* Sibling-call tail jump matches the original frameless j cam_rig_reset. */
#pragma GCC optimize ("optimize-sibling-calls")

struct CamRaceSlotEntry {
    u32 rigs[11];
    volatile s32 active_slot;
};

extern void cam_rig_reset(u32 rig, s32 player_idx); /* func_00157B00 */
extern struct CamRaceSlotEntry D_001F1C40[];
extern s32 D_001F1BD8[];

/*
 * cam_race_pop_override_slot (@orig func_0015C190)
 *
 * Restores the player's saved race camera slot from D_001F1BD8[player_idx],
 * resets the saved slot to -1, and tail-calls cam_rig_reset.
 */
void cam_race_pop_override_slot(s32 player_idx)
{
    struct CamRaceSlotEntry *entry = &D_001F1C40[player_idx];
    s32 *saved = &D_001F1BD8[player_idx];
    entry->active_slot = *saved;
    *saved = -1;
    cam_rig_reset(entry->rigs[entry->active_slot], player_idx);
}
