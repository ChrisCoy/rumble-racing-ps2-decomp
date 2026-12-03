#include "ps2types.h"

extern void scene_queue_object(u8 *render_obj, s32 lod); /* func_0016BA20 */

/*
 * car_attach_mesh_submit (@orig func_0013F250)
 *
 * Submits a car attachment mesh's render object (+0x30) to the scene when its
 * parent physics object's LOD byte (+0x88) is < 2.
 */
void car_attach_mesh_submit(void *attach_mesh)
{
    s8 *phys = *(s8 **)attach_mesh;
    if (phys[0x88] < 2) {
        scene_queue_object((u8 *)attach_mesh + 0x30, phys[0x88]);
    }
}
