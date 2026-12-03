/* @orig func_00156F90 0x00156F90 */
#include "ps2types.h"

extern f32 D_001EA740[]; /* per-sector ceiling height offset table ($gp-0x6FB0) */

/* Decays the camera ceiling-clearance height (+0x4C) toward the current sector's ceiling and clamps cam_pos->y. */
void cam_update_ceiling_clamp(void *cam_rig, void *cam_pos)
{
    u32 ceiling_idx = 0;
    void *cam = *(void **)cam_rig;
    if (cam != NULL) {
        void *sector = *(void **)((u8 *)cam + 0x5bc);
        if (sector != NULL) {
            ceiling_idx = (*(u16 *)((u8 *)sector + 0xe) >> 7) & 0xf;
        }
    }

    f32 base_y = *(f32 *)((u8 *)cam_rig + 4);
    f32 target = base_y + D_001EA740[ceiling_idx];
    f32 current = *(f32 *)((u8 *)cam_rig + 0x4c);

    if (target <= current) {
        if (target < current) {
            f32 rate = (ceiling_idx < 8) ? 2.1875f : 17.5f;
            f32 decayed = *(f32 *)((u8 *)cam_rig + 0x4c) - (0.0166600000858f * rate);
            if (decayed < target) {
                *(f32 *)((u8 *)cam_rig + 0x4c) = target;
            } else {
                *(f32 *)((u8 *)cam_rig + 0x4c) = decayed;
            }
        }
    } else {
        *(f32 *)((u8 *)cam_rig + 0x4c) = target;
    }

    if (ceiling_idx >= 9) {
        f32 clamped = *(f32 *)((u8 *)cam_rig + 0x4c);
        f32 pos_y = *(f32 *)((u8 *)cam_pos + 4);
        if (!(pos_y <= clamped)) {
            *(f32 *)((u8 *)cam_pos + 4) = clamped;
        }
    }
}
