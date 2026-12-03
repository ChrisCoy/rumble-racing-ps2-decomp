/* @orig func_00158820 0x00158820 */
#include "ps2types.h"

extern void *heap_alloc(s32 size, s32 heap_id, s32 align);
extern void cam_rig_copy_params(void *rig, u32 desc);
extern void cam_rig_fixed_update(void); /* func_001586B0 */
extern u8 D_001585A0[];

/**
 * Allocates a 0x90-byte fixed camera rig (heap 2, 64-byte aligned), copies
 * base rig parameters from `desc`, and binds cam_rig_fixed_update (+0x20)
 * and reset callback D_001585A0 (+0x48).
 *
 * @orig func_00158820
 */
void *cam_rig_fixed_create(u32 desc)
{
    u8 *rig = (u8 *)heap_alloc(0x90, 2, 0x40);

    cam_rig_copy_params(rig, desc);
    *(void (**)(void))(rig + 0x20) = cam_rig_fixed_update;
    *(u32 *)(rig + 0x24) = 0;
    *(void **)(rig + 0x48) = (void *)D_001585A0;
    return rig;
}
