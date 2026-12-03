#include "ps2types.h"

#define CAM_RACE_SLOTS_MAX 10

typedef struct {
    u32 rigs[CAM_RACE_SLOTS_MAX];
    s32 count;
} CamRaceSlotList;

/*
 * cam_race_slots_add (@orig func_0015C010)
 *
 * Appends a camera rig pointer to a player's 10-entry race camera slot list.
 */
void cam_race_slots_add(CamRaceSlotList *list, u32 rig_ptr)
{
    s32 count = list->count;
    if (count < CAM_RACE_SLOTS_MAX) {
        list->count = count + 1;
        list->rigs[count] = rig_ptr;
    }
}
