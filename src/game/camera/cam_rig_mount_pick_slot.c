/* @orig func_0015A9B0 0x0015A9B0 */
#include "ps2types.h"

extern s32 math_rand_next_a(void);

/**
 * Reset callback (+0x24) for the multi-mount camera rig: when the mount count
 * at +0x138 is >= 2, randomly selects slot 0 or 1 into +0x13C.
 *
 * @orig func_0015A9B0
 */
void cam_rig_mount_pick_slot(u8 *rig)
{
    s32 mount_count = *(s32 *)(rig + 0x138);
    if (mount_count >= 2) {
        s32 r = math_rand_next_a();
        *(u32 *)(rig + 0x13c) = (r & 1) == 0;
    }
}
