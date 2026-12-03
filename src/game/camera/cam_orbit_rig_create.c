#include "ps2types.h"

extern void *heap_alloc(u32 size, u32 align, u32 flags);               /* func_00120E60 */
extern void *cam_rig_copy_params(void *rig, const void *cfg);          /* func_00156F50 */
extern void cam_orbit_update(void *rig, void *unused, f32 dt);         /* func_0015BC70 */

struct CamOrbitCfg {
    u8 pad_00[0x1c];
    f32 radius;
    f32 start_angle;
    f32 height;
    f32 angular_speed;
};

struct CamOrbitRig {
    u8 pad_00[0x20];
    void (*update_fn)(void);
    u32 on_reset_fn;
    u8 pad_28[0x84 - 0x28];
    f32 radius;
    f32 angle;
    f32 height;
    f32 angular_speed;
};

/*
 * cam_orbit_rig_create (@orig func_0015BEC0)
 *
 * Allocates a 0xA0-byte orbit camera rig, copies base rig params from `cfg`,
 * binds `cam_orbit_update`, and copies radius/angle/height/speed.
 */
struct CamOrbitRig *cam_orbit_rig_create(const struct CamOrbitCfg *cfg)
{
    struct CamOrbitRig *rig;

    rig = (struct CamOrbitRig *)heap_alloc(0xa0, 2, 0x40);
    cam_rig_copy_params(rig, cfg);

    rig->update_fn = (void (*)(void))cam_orbit_update;
    rig->on_reset_fn = 0;

    rig->radius = cfg->radius;
    rig->angle = cfg->start_angle;
    rig->height = cfg->height;
    rig->angular_speed = cfg->angular_speed;
    return rig;
}
