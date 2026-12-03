#include "ps2types.h"

extern u32 *heap_alloc(u32 size, u32 align, u32 flags); /* func_00120E60 */

extern s32 D_001F4A88; /* total allocated particle shapes */

struct ParticleShapeEntry {
    u32 *packet;
    u32 qwc;
};

extern struct ParticleShapeEntry D_001F4A20[];

/*
 * particle_shape_begin (@orig func_001B7640)
 *
 * Allocates a VU1 UNPACK+GIF particle shape packet for `vert_count` vertices,
 * records it in D_001F4A20[shape_idx], writes the 5-word VIF/GIF header, and
 * returns a pointer to the first vertex slot.
 */
u32 *particle_shape_begin(s32 shape_idx, u32 vert_count)
{
    u32 *buf;

    D_001F4A88++;
    buf = heap_alloc((vert_count + 2) << 4, 2, 0x10);
    D_001F4A20[shape_idx].packet = buf;
    D_001F4A20[shape_idx].qwc = vert_count + 2;

    buf[0] = ((vert_count + 1) << 16) | 0x6C00C006; /* VIF UNPACK V4-32 @ 6 */
    buf[1] = vert_count | 0x8000;                    /* GIF NLOOP | EOP */
    buf[2] = 0x20264000;                             /* GIF PRE/PRIM/NREG */
    buf[3] = 0x41;                                   /* GIF REGS: RGBAQ, XYZ2 */
    buf[4] = 0;

    return buf + 5;
}
