#include "ps2types.h"

/* Sibling-call tail jump matches the original frameless j cam_rig_reset. */
#pragma GCC optimize ("optimize-sibling-calls")

extern u8 D_001F1BE0[];
extern void cam_rig_reset(u32 rig, s32 player_idx); /* func_00157B00 */

#define CAM_SLOT_ENTRY_SIZE 0x30

/*
 * cam_director_select_slot (@orig func_0015C9A0)
 *
 * Switches player `player_idx` to camera rig slot `slot` and resets that rig.
 */
void cam_director_select_slot(s32 player_idx, s32 slot)
{
    u8 *entry = D_001F1BE0 + player_idx * CAM_SLOT_ENTRY_SIZE;
    *(s32 *)(entry + 0x2c) = slot;
    cam_rig_reset(*(u32 *)(entry + (slot << 2)), player_idx);
}
