/* @orig func_001A52D0 0x001A52D0 */
#include "ps2types.h"

extern s8 D_00228887;   /* championship/cup mode flag */
extern u8 D_002287BE[]; /* cup-mode unlock table (stride 14) */
extern u8 D_002287AE[]; /* single-race track unlock table (stride 2) */

/* Returns 1 if the track/cup at (index, sub_idx) is unlocked in the current mode, else 0. */
u64 frontend_is_track_unlocked(s32 index, s32 sub_idx)
{
    if (D_00228887 != 0) {
        if (D_002287BE[index * 14] == 1) {
            return 1;
        }
    } else {
        if (D_002287AE[index * 2 + sub_idx] == 1) {
            return 1;
        }
    }
    return 0;
}
