#include "ps2types.h"

#define CAM_SLOT_LIST_MAX 10

typedef struct {
    u32 rigs[CAM_SLOT_LIST_MAX];
    s32 count;
} CamSlotList;

/*
 * cam_slot_list_add (@orig func_0015C970)
 *
 * Appends a camera rig pointer to a player's 10-entry camera slot list if
 * space remains.
 */
void cam_slot_list_add(CamSlotList *list, u32 rig_ptr)
{
    s32 index = list->count;
    if (index < CAM_SLOT_LIST_MAX) {
        list->count = index + 1;
        list->rigs[index] = rig_ptr;
    }
}
