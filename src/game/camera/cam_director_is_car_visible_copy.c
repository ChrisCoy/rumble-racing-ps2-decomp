#include "ps2types.h"

extern u32 cam_director_get_active(s32 player); /* func_0015DA30 */
extern u8 D_000005B4[];                         /* CamTargetSlot table ($gp+0x5B4, stride 0x14) */

/* Byte-for-byte duplicate of cam_director_is_car_visible (0015DAA0). */
s32 cam_director_is_car_visible_copy(s32 player, s32 car_ptr)
{
    u8 *ctrl = (u8 *)cam_director_get_active(player);

    if ((*(u32 *)(ctrl + 0x44) & 1) == 0) {
        return 1;
    }

    s32 idx = *(s32 *)(ctrl + 0x40);
    s32 val = *(s32 *)(D_000005B4 + idx * 20);

    if (val == car_ptr) {
        return 0;
    }

    return 1;
}
