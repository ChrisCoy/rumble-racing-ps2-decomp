/* @orig func_00156C20 0x00156C20 */
#include "ps2types.h"

extern void cam_bind_target_car(s32 player_idx, u8 *prev_target);

typedef struct CamTargetRigSlot {
    u32 target_actor;
    u32 rig_data;
    u32 prev_target;
    u32 init_timer;
    u32 timer;
} CamTargetRigSlot;

#define CAM_TARGET_RIG_SLOTS ((CamTargetRigSlot *)(ps2_gp + 0x4B0))

/* Detaches player_idx's camera target-lock rig and restores the previous camera target if any. */
void cam_target_rig_detach(s32 player_idx) {
    u32 prev = CAM_TARGET_RIG_SLOTS[player_idx].prev_target;
    if (prev != 0) {
        cam_bind_target_car(player_idx, (u8 *)prev);
    }
    CAM_TARGET_RIG_SLOTS[player_idx].prev_target = 0;
    CAM_TARGET_RIG_SLOTS[player_idx].target_actor = 0;
}
