/* @orig func_0013ED50 0x0013ED50 */
#include "ps2types.h"

extern void car_mesh_submit_base(u8 *mesh, s32 arg1); /* func_0013DBE0 */
extern void scene_queue_object(void *render_obj, ...);

/**
 * Submit callback for animated car meshes: submits base mesh via func_0013DBE0,
 * then queues the animated sub-objects at +0x5E0 and +0x670 when LOD < 2.
 *
 * @orig func_0013ED50
 */
void car_mesh_anim_submit(u8 *mesh, s32 arg1)
{
    u8 *car;

    car_mesh_submit_base(mesh, arg1);
    car = *(u8 **)mesh;
    if ((s8)car[0x88] < 2) {
        if (*(s32 *)(mesh + 0x650) != 0) {
            if (*(s32 *)(mesh + 0x5d4) > 0 || *(s32 *)(mesh + 0x6e0) == 0) {
                scene_queue_object(mesh + 0x5e0, (s32)(s8)car[0x88]);
            }
        }
        if (*(s32 *)(mesh + 0x6e0) != 0) {
            car = *(u8 **)mesh;
            scene_queue_object(mesh + 0x670, (s32)(s8)car[0x88]);
        }
    }
}
