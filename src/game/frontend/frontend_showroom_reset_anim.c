#include "ps2types.h"

struct ShowroomCarState {
    u8 pad[0x34];
    u8 rev_flag;
};

struct ShowroomAnimSlot {
    f32 timer;
    s32 state;
    s32 flags;
};

extern struct ShowroomAnimSlot D_001F4BB0[]; /* gp+0x34c0 */

/*
 * frontend_showroom_reset_anim (@orig func_001C67A0)
 *
 * Clears the showroom car's rev flag (+0x34) and resets its animation timer
 * slot in D_001F4BB0[slot_idx] to (2.0s, state=1, flags=0).
 */
void frontend_showroom_reset_anim(s32 slot_idx)
{
    (*(struct ShowroomCarState **)(GP32(0x120C) + 0x780 + slot_idx * 4))->rev_flag = 0;
    D_001F4BB0[slot_idx].timer = 2.0f;
    D_001F4BB0[slot_idx].state = 1;
    D_001F4BB0[slot_idx].flags = 0;
}
