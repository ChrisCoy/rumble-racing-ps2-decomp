/* @orig func_0015AA00 0x0015AA00 */
#include "ps2types.h"

/* 128-bit vector / quadword structure for 16-byte aligned lq/sq copies */
typedef struct {
    u32 w[4];
} QuadWord;

extern void *heap_alloc(u32 size, u32 type, u32 flags); /* func_00120E60 */
extern void cam_rig_copy_params(void *dst, void *src); /* func_00156F50 */
extern void math_euler_to_matrix(f32 rx, f32 ry, f32 rz, void *out); /* func_00121780 */
extern void func_0015A5F0(void);
extern void cam_rig_mount_pick_slot(u8 *rig); /* func_0015A9B0 */

/**
 * Allocates a 0x150-byte multi-mount camera rig (heap 2, 64-byte aligned),
 * copies base rig parameters, builds Euler transform matrices for each mount
 * slot, and binds update (func_0015A5F0) and reset (cam_rig_mount_pick_slot) callbacks.
 *
 * @orig func_0015AA00
 */
void *cam_rig_mount_create(u8 *desc)
{
    u8 *rig;
    s32 mount_count;
    s32 i;

    rig = (u8 *)heap_alloc(0x150, 2, 0x40);
    cam_rig_copy_params(rig, desc);

    mount_count = *(s32 *)(desc + 0x60);
    *(s32 *)(rig + 0x138) = mount_count;
    *(u32 *)(rig + 0x13c) = 0;

    for (i = 0; i < *(volatile s32 *)(rig + 0x138); i++) {
        f32 rx = *(f32 *)(desc + 0x40 + i * 4);
        f32 ry = *(f32 *)(desc + 0x48 + i * 4);
        f32 rz = *(f32 *)(desc + 0x50 + i * 4);
        math_euler_to_matrix(rx, ry, rz, rig + i * 0x40 + 0xb0);
        ps2_copy_qword(rig + i * 0x40 + 0xe0, desc + i * 0x10 + 0x20);
        ps2_copy_qword(rig + i * 0x10 + 0x90, desc + i * 0x10 + 0x20);
        *(u32 *)(rig + i * 4 + 0x130) = *(u32 *)(desc + i * 4 + 0x58);
    }

    *(u32 *)(rig + 0x140) = *(u32 *)(desc + 0x64);
    *(f32 *)(rig + 0x18) = *(f32 *)(desc + 0xc);
    *(void **)(rig + 0x20) = (void *)func_0015A5F0;
    *(void **)(rig + 0x24) = (void *)cam_rig_mount_pick_slot;

    return rig;
}
