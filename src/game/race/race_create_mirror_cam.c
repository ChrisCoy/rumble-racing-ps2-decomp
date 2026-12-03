/* @orig func_00164A40 0x00164A40 */
#include "ps2types.h"

extern u64 camera_create(s32 cam_id);
extern void camera_set_viewport(u32 cam, s32 mode, f32 x, f32 y, f32 w, f32 h);

/* Creates the top-center rearview mirror camera (viewport 161, 10, 190x70). */
u64 race_create_mirror_cam(void) {
    u64 cam = camera_create(-1);
    camera_set_viewport(cam, 0, 161.0f, 10.0f, 190.0f, 70.0f);
    return cam;
}
