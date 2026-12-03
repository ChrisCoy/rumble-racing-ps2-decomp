#include "ps2types.h"

extern void *heap_alloc(u32 size, u32 align, u32 flags);    /* func_00120E60 */
extern void car_mesh_anim_init(void *desc, void *mesh);     /* func_0013F150 */

#define CAR_MESH_ANIM_SIZE 0x740

/*
 * car_mesh_anim_create (@orig func_0013F200)
 *
 * Allocates a 0x740-byte animated car body mesh and initializes it via
 * car_mesh_anim_init(desc, mesh).
 */
void *car_mesh_anim_create(void *desc)
{
    void *mesh;

    mesh = heap_alloc(CAR_MESH_ANIM_SIZE, 2, 0x40);
    car_mesh_anim_init(desc, mesh);
    return mesh;
}
