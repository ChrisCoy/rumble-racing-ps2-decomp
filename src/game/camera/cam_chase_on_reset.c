#include "ps2types.h"

extern void cam_chase_eval_matrix(void *rig, u32 unused, u32 out_mat); /* func_0015B9F0 */

/*
 * cam_chase_on_reset (@orig func_0015BB50)
 *
 * Reset callback for chase camera rigs: snaps the camera matrix (+0x2C0) to
 * the target car, zeroes velocity/damping vector (+0x90..0x9F), and resets
 * blend weight (+0xC8) to 1.0f.
 */
void cam_chase_on_reset(u8 *rig, u32 unused)
{
    u32 cam_ptr = *(u32 *)rig;
    cam_chase_eval_matrix(rig, unused, cam_ptr + 0x2c0);
    *(u64 *)(rig + 0x90) = 0;
    *(u64 *)(rig + 0x98) = 0;
    *(f32 *)(rig + 0xc8) = 1.0f;
}
