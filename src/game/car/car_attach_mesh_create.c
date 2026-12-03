#include "ps2types.h"

extern void *heap_alloc(s32 size, s32 align, s32 flags);      /* func_00120E60 */
extern void car_attach_mesh_init(void *desc, void *attach);   /* func_0013F4B0 */

#define CAR_ATTACH_MESH_SIZE 0xC0

/*
 * car_attach_mesh_create (@orig func_0013F530)
 *
 * Allocates a 0xC0-byte car attachment mesh and initializes it via
 * car_attach_mesh_init(desc, attach).
 */
void *car_attach_mesh_create(void *desc)
{
    void *attach;

    attach = heap_alloc(CAR_ATTACH_MESH_SIZE, 2, 0x40);
    car_attach_mesh_init(desc, attach);
    return attach;
}
