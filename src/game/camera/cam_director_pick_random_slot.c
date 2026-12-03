#include "ps2types.h"

extern s32 math_rand_next_a(void);                 /* func_00127ED0 */
extern void cam_director_select_slot(s32 player, s32 slot); /* func_0015C9A0 */

typedef struct CamBankSlot {
    u8  pad_00[0x2C];
    u32 active_slot; /* +0x2C */
} CamBankSlot;

_Static_assert(sizeof(CamBankSlot) == 0x30, "CamBankSlot size");

/*
 * Picks a random replay camera slot (1..7) allowed by `mask` and distinct
 * from the player's current slot, then selects it via func_0015C9A0.
 */
void cam_director_pick_random_slot(s32 player, u32 mask)
{
    CamBankSlot *banks = (CamBankSlot *)(ps2_gp + 0x4F0);
    s32 rand_val;
    s32 count;
    u32 candidate;

    rand_val = math_rand_next_a();
    candidate = ((u32)rand_val % 7) + 1;

    if ((mask & 0xff) != 0) {
        for (count = 0; count < 7; count++) {
            if (candidate != banks[player].active_slot) {
                if ((mask & (1u << candidate)) != 0) {
                    break;
                }
            }
            candidate++;
            if (candidate >= 8) {
                candidate = 1;
            }
        }
        cam_director_select_slot(player, (s32)candidate);
    }
}
