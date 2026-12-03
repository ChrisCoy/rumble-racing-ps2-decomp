/* @orig func_001A52B0 0x001A52B0 */
#include "ps2types.h"

extern u8 D_00228742[]; /* 36 x 3 car unlock flags */

/* Returns the unlock flag for (car_idx, tier) from the save-data car unlock table. */
u8 frontend_get_car_unlock(s32 car_idx, s32 tier)
{
    return D_00228742[car_idx * 3 + tier];
}
