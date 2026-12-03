#include "ps2types.h"

struct CamRaceSlotEntry {
    u32 rigs[10];     /* 0x00 - 0x27 */
    s32 count;        /* 0x28 */
    s32 active_slot;  /* 0x2C */
};

extern s32 D_001F1BD8[];                    /* saved override slot per player */
extern s32 D_001F22B8;                      /* race frame timer */
extern struct CamRaceSlotEntry D_001F1C40[];
extern void cam_rig_reset(u32 rig, s32 player_idx); /* func_00157B00 */

/*
 * cam_race_cycle_view (@orig func_0015C040)
 *
 * Advances player `player_idx` to the next race camera view (wrapping back to
 * slot 3 once reaching `count`), resets that rig, and clears any saved slot.
 */
void cam_race_cycle_view(s32 player_idx)
{
    if (D_001F1BD8[player_idx] == -1 || D_001F22B8 < 0xE10) {
        struct CamRaceSlotEntry *entry = &D_001F1C40[player_idx];
        entry->active_slot++;
        if (entry->active_slot >= entry->count) {
            entry->active_slot = 3;
        }
        cam_rig_reset(entry->rigs[entry->active_slot], player_idx);
        D_001F1BD8[player_idx] = -1;
    }
}
