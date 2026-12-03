#include "ps2types.h"

struct CarMeshVtable {
    u8 pad0[8];
    void (*submit_fn)(struct CarMeshVtable *, u32);
};

struct CarPhysicsObj {
    u8 pad0[0x14];
    struct CarMeshVtable *mesh; /* 0x14 */
    u8 pad18[0x18];
    u32 submit_arg;             /* 0x30 */
    u8 pad34[0x9c0];
    u32 flags;                  /* 0x9f4 */
};

/*
 * car_submit_visual_mesh (@orig func_001398D0)
 *
 * Invokes the car's visual mesh submit callback and sets the rendered flag
 * (0x10000000) in car->flags.
 */
void car_submit_visual_mesh(struct CarPhysicsObj *car)
{
    struct CarMeshVtable *mesh = car->mesh;
    mesh->submit_fn(mesh, car->submit_arg);
    car->flags |= 0x10000000;
}
