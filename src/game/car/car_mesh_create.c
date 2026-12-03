#include "ps2types.h"

extern void *heap_alloc(s32 size, s32 align, s32 flags);       /* func_00120E60 */
extern void car_mesh_init(void *desc, void *mesh);             /* func_0013E420 */

/* $s0/$s1 reserved so the saved frame matches the original's 16-byte sq layout
 * (downstream car_build_body_and_physics -> fx_mesh_grid_create reads stale stack). */
register u64 r_s0 __asm__("$16");
register u64 r_s1 __asm__("$17");

#define CAR_MESH_SIZE 0x5E0

/*
 * car_mesh_create (@orig func_0013E6E0)
 *
 * Allocates a 0x5E0-byte car body/wheel visual mesh object and initializes it
 * via car_mesh_init(desc, mesh).
 */
void *car_mesh_create(void *desc)
{
    volatile u64 save[4];
    void *mesh;

    save[0] = r_s0;
    save[1] = 0;
    save[2] = r_s1;
    save[3] = 0;

    r_s1 = (u64)(s64)(s32)desc;
    r_s0 = (u64)(s64)(s32)heap_alloc(CAR_MESH_SIZE, 2, 0x40);
    car_mesh_init((void *)(u32)r_s1, (void *)(u32)r_s0);
    mesh = (void *)(u32)r_s0;

    r_s1 = save[2];
    r_s0 = save[0];
    return mesh;
}
