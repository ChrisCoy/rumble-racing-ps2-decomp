#include "ps2types.h"

extern void camera_set_fov(u32 cam, s32 immediate, f32 fov); /* func_00155500 */
extern void cam_update_ceiling_clamp(void *rig, void *pos); /* func_00156F90 */

/* Ribbon trail manager (-0x3E08($gp)): +0x08 holds current double-buffer pointer. */
extern void *D_001ED8E8;

struct CamRig {
    u8 *camera;                                 /* 0x00 */
    u8 pad04[0x8];                              /* 0x04 */
    f32 default_fov;                            /* 0x0c */
    u8 pad10[0x14];                             /* 0x10 */
    void (*on_reset)(struct CamRig *, void *);  /* 0x24 */
    u8 pad28[0x24];                             /* 0x28 */
    u32 timer_a;                                /* 0x4c */
    u32 timer_b;                                /* 0x50 */
    u8 pad54[0x2c];                             /* 0x54 */
    u32 blend_state;                            /* 0x80 */
};

struct FxRibbonMgrView {
    u8 pad[8];
    u8 *cur_buf;                                /* 0x08 */
};

/*
 * cam_rig_reset (@orig func_00157B00)
 *
 * Resets a camera rig on cut/snap: flags ribbon trails for reset, restores
 * default FOV, clears rig timers, invokes optional on_reset callback, clamps
 * ceiling height, and sets camera mode word (+0x650) to 4.
 */
void cam_rig_reset(struct CamRig *rig, void *arg)
{
    struct FxRibbonMgrView *ribbon_mgr = (struct FxRibbonMgrView *)D_001ED8E8;

    if (ribbon_mgr->cur_buf != NULL) {
        ribbon_mgr->cur_buf[0x57e48] = 1;
    }

    camera_set_fov((u32)rig->camera, 1, rig->default_fov);

    rig->timer_a = 0;
    rig->timer_b = 0;
    rig->blend_state = 0;

    if (rig->on_reset != NULL) {
        rig->on_reset(rig, arg);
    }

    cam_update_ceiling_clamp(rig, rig->camera + 0x2f0);

    *(u32 *)(rig->camera + 0x650) = 4;
}
