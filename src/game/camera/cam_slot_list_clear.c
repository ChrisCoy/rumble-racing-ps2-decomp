#include "ps2types.h"

typedef struct {
    u8 pad_00[0x28];
    u32 count;        /* 0x28 */
    u32 active_slot;  /* 0x2c */
} CamSlotList;

/*
 * cam_slot_list_clear (@orig func_0015C960)
 *
 * Resets a player's camera rig slot list count and active slot index to 0.
 */
void cam_slot_list_clear(CamSlotList *list)
{
    list->active_slot = 0;
    list->count = 0;
}
