#include "ps2types.h"

extern u8 D_001EAC80[]; /* 36-entry car roster table, stride 0x1C */

#define CAR_ROSTER_COUNT  36
#define CAR_ROSTER_STRIDE 0x1C

/*
 * frontend_find_car_by_model_id (@orig func_001C5BB0)
 *
 * Searches the 36-entry car roster table D_001EAC80 for an entry whose model
 * ID byte (+6) equals `model_id`. Returns the car index or -1 if not found.
 */
s32 frontend_find_car_by_model_id(u32 model_id)
{
    s32 i;
    const u8 *p = D_001EAC80;

    for (i = 0; i < CAR_ROSTER_COUNT; i++, p += CAR_ROSTER_STRIDE) {
        if ((u32)p[6] == model_id) {
            return i;
        }
    }
    return -1;
}
