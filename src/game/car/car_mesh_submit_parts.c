#include "ps2types.h"

extern void car_mesh_submit_base(u8 *mesh, s32 flags);
extern void scene_queue_object(void *render_obj, s32 layer); /* func_0016BA20 */

struct CarPhysicsVis {
    u8 pad[0x88];
    s8 hidden;
};

struct CarMeshParts {
    struct CarPhysicsVis *phys;
    u8 pad_004[0x5dc];
    u8 part_a[0x70];       /* 0x5e0 */
    s32 part_a_active;     /* 0x650 */
    u8 pad_654[0x1c];
    u8 part_b[0x70];       /* 0x670 */
    s32 part_b_active;     /* 0x6e0 */
};

/*
 * car_mesh_submit_parts (@orig func_0013E730)
 *
 * Submits the car's base chassis/wheels via func_0013DBE0, and when visible
 * (phys->hidden == 0) queues up to two optional sub-mesh parts (+0x5E0, +0x670).
 */
void car_mesh_submit_parts(struct CarMeshParts *mesh, s32 flags)
{
    car_mesh_submit_base((u8 *)mesh, flags);

    if (mesh->phys->hidden == 0) {
        if (mesh->part_a_active != 0) {
            scene_queue_object(mesh->part_a, 0);
        }
        if (mesh->part_b_active != 0) {
            scene_queue_object(mesh->part_b, 0);
        }
    }
}
