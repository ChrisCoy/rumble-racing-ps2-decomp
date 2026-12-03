/* @orig func_0013ED00 0x0013ED00 */
#include "ps2types.h"

extern u64 heap_alloc(s32 size, s32 heap_id, s32 align);
extern void car_mesh_ext_init(u32 desc, u32 mesh); /* func_0013EC00 */

/**
 * Allocates a 0x790-byte extended car mesh object (heap 2, 64-byte aligned)
 * and initializes it via car_mesh_ext_init.
 *
 * @orig func_0013ED00
 */
u64 car_mesh_ext_create(u32 desc)
{
    u64 mesh = heap_alloc(0x790, 2, 0x40);
    car_mesh_ext_init(desc, mesh);
    return mesh;
}
