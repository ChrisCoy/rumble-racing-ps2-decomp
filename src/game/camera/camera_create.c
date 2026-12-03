/* @orig func_001549B0 0x001549B0 */
#include "ps2types.h"
#include "game/camera.h"

extern void *heap_alloc(u32 size, u32 mode, u32 align); /* func_00120E60 */
extern void camera_init(Camera *cam); /* func_001548A0 */
extern void camera_create_actor(Camera *cam); /* func_00154070 */

/**
 * camera_create - allocate and initialize a 0x660-byte Camera object.
 *
 * Stores `cam_id` at cam->cam_id (+0x5D8) and calls func_00154070(cam) if cam_id >= 0.
 * 4 callers (func_00164A40, func_001670A0, func_00184A60, func_001B5CD0).
 * @orig func_001549B0
 */
Camera *camera_create(s32 cam_id)
{
    Camera *cam;

    cam = (Camera *)heap_alloc(CAMERA_OBJECT_SIZE, 1, 1);
    camera_init(cam);
    cam->cam_id = cam_id;
    if (cam_id >= 0) {
        camera_create_actor(cam);
    }
    return cam;
}
