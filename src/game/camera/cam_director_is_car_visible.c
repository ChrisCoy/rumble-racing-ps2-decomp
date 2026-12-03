#include "ps2types.h"

typedef struct CamCtrlVis {
    u8  pad[0x40];
    s32 target_idx; /* +0x40 */
    u32 flags;      /* +0x44: bit 0 = hide target car (bumper/hood cam) */
} CamCtrlVis;

typedef struct CamTargetSlot {
    s32 car_ptr;
    u8  pad[0x10];
} CamTargetSlot;

extern CamCtrlVis *cam_director_get_active(s32 player); /* func_0015DA30 */

#define CAM_TARGET_TABLE ((CamTargetSlot *)(ps2_gp + 0x5B4))

/* Returns 0 if `car_ptr` should be hidden for `player`'s active camera (bumper cam), else 1. */
s32 cam_director_is_car_visible(s32 player, s32 car_ptr)
{
    CamCtrlVis *ctrl = cam_director_get_active(player);

    if ((ctrl->flags & 1) == 0) {
        return 1;
    }

    if (CAM_TARGET_TABLE[ctrl->target_idx].car_ptr == car_ptr) {
        return 0;
    }

    return 1;
}
