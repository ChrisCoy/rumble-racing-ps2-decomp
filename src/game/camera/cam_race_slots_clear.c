#include "ps2types.h"

typedef struct {
    u8 pad_00[0x28];
    volatile u32 count;        /* +0x28 */
    volatile u32 active_slot;  /* +0x2c */
} CamRaceSlotList;

/*
 * cam_race_slots_clear (@orig func_0015C000)
 *
 * Resets a player's race camera slot list active_slot (+0x2C) and count (+0x28)
 * to 0. Volatile fields preserve the original store order (0x2C before 0x28).
 */
void cam_race_slots_clear(CamRaceSlotList *list)
{
    list->active_slot = 0;
    list->count = 0;
}
