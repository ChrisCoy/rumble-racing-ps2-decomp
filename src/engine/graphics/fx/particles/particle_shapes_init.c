/* @orig func_001B7A90 0x001B7A90 */
#include "ps2types.h"

extern void particle_build_ring_mesh(s32 slot_idx, s32 sides);
extern void particle_build_star_mesh(s32 slot_idx, s32 points);

/* Initializes the particle VU1 MSCAL header and builds the 13 procedural disc/star shape meshes. */
void particle_shapes_init(void)
{
    GP32(0x3320) = 0x14000000 | (0x0D90 >> 3); /* VIF1 MSCAL 0x1B2 */
    GP32(0x3324) = 0;
    GP32(0x3328) = 0;
    GP32(0x332C) = 0;

    particle_build_ring_mesh(8, 3);
    particle_build_ring_mesh(9, 4);
    particle_build_ring_mesh(10, 5);
    particle_build_ring_mesh(11, 6);
    particle_build_ring_mesh(12, 8);
    particle_build_ring_mesh(0, 10);
    particle_build_ring_mesh(1, 16);
    particle_build_ring_mesh(2, 24);
    particle_build_ring_mesh(3, 32);

    particle_build_star_mesh(4, 1);
    particle_build_star_mesh(5, 2);
    particle_build_star_mesh(6, 3);
    particle_build_star_mesh(7, 4);
}
