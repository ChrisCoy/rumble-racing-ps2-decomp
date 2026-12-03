/* @orig func_001C9770 0x001C9770 */
#include "ps2types.h"

/*
 * func_001C9770:
 * Initializes and transforms vertex/color arrays for particle or quad geometry.
 * Performs 2 iterations updating positions, offsets by scaled factors of 0.04f,
 * sets vertex color/alpha attributes, and finally clears 12 color components.
 */

extern u8 *D_001ED9F0;

void minimap_build_rect_quads(u8 *base)
{
    f32 *gp_data = (f32 *)&D_001ED9F0[0];
    f32 pos[4];
    f32 f6;
    f32 f8;
    f32 *vtx;
    f32 *col;
    s32 i;

    /* Copy initial 16-byte vector (4 floats) */
    pos[0] = *(f32 *)((u8 *)gp_data + 0x6b0);
    pos[1] = *(f32 *)((u8 *)gp_data + 0x6b4);
    pos[2] = *(f32 *)((u8 *)gp_data + 0x6b8);
    pos[3] = *(f32 *)((u8 *)gp_data + 0x6bc);

    vtx = (f32 *)(base + 0x20);
    col = (f32 *)(base + 0xe0);

    f6 = *(f32 *)((u8 *)gp_data + 0x6c0);
    f8 = *(f32 *)((u8 *)gp_data + 0x6c4);

    for (i = 0; i < 2; i++) {
        f32 dx = 0.04f * f8;
        f32 dy = 0.04f * f6;

        /* Quad 0 */
        vtx[0]  = pos[0];
        vtx[1]  = pos[1];
        vtx[2]  = pos[2];
        vtx[3]  = pos[3];
        vtx[4]  = pos[0];
        vtx[5]  = pos[1];
        vtx[6]  = pos[2];
        vtx[7]  = pos[3];
        vtx[8]  = pos[0];
        vtx[9]  = pos[1];
        vtx[10] = pos[2];
        vtx[11] = pos[3];

        vtx[4] += dx;
        vtx[5] += dy;
        vtx[8] += dy;
        vtx[9] -= dx;

        col[0]  = 0.95f; /* 0x3f733333 */
        col[1]  = 0.95f;
        col[2]  = 0.95f;
        col[3]  = 1.0f;  /* 0x3f800000 */
        col[4]  = 0.95f;
        col[5]  = 0.95f;
        col[6]  = 0.95f;
        col[7]  = 0.0f;
        col[8]  = 0.95f;
        col[9]  = 0.95f;
        col[10] = 0.95f;
        col[11] = 0.0f;

        /* Quad 1 */
        vtx += 12;
        col += 12;

        vtx[0]  = pos[0];
        vtx[1]  = pos[1];
        vtx[2]  = pos[2];
        vtx[3]  = pos[3];
        vtx[4]  = pos[0];
        vtx[5]  = pos[1];
        vtx[6]  = pos[2];
        vtx[7]  = pos[3];
        vtx[8]  = pos[0];
        vtx[9]  = pos[1];
        vtx[10] = pos[2];
        vtx[11] = pos[3];

        vtx[4] -= dx;
        vtx[5] -= dy;
        vtx[8] += dy;
        vtx[9] -= dx;

        col[0]  = 0.95f;
        col[1]  = 0.95f;
        col[2]  = 0.95f;
        col[3]  = 1.0f;
        col[4]  = 0.95f;
        col[5]  = 0.95f;
        col[6]  = 0.95f;
        col[7]  = 0.0f;
        col[8]  = 0.95f;
        col[9]  = 0.95f;
        col[10] = 0.95f;
        col[11] = 0.0f;

        /* Quad 2 */
        vtx += 12;
        col += 12;

        vtx[0]  = pos[0];
        vtx[1]  = pos[1];
        vtx[2]  = pos[2];
        vtx[3]  = pos[3];
        vtx[4]  = pos[0];
        vtx[5]  = pos[1];
        vtx[6]  = pos[2];
        vtx[7]  = pos[3];
        vtx[8]  = pos[0];
        vtx[9]  = pos[1];
        vtx[10] = pos[2];
        vtx[11] = pos[3];

        vtx[4] += dx;
        vtx[5] += dy;
        vtx[8] -= dy;
        vtx[9] += dx;

        col[0]  = 0.95f;
        col[1]  = 0.95f;
        col[2]  = 0.95f;
        col[3]  = 1.0f;
        col[4]  = 0.95f;
        col[5]  = 0.95f;
        col[6]  = 0.95f;
        col[7]  = 0.0f;
        col[8]  = 0.95f;
        col[9]  = 0.95f;
        col[10] = 0.95f;
        col[11] = 0.0f;

        /* Quad 3 */
        vtx += 12;
        col += 12;

        vtx[0]  = pos[0];
        vtx[1]  = pos[1];
        vtx[2]  = pos[2];
        vtx[3]  = pos[3];
        vtx[4]  = pos[0];
        vtx[5]  = pos[1];
        vtx[6]  = pos[2];
        vtx[7]  = pos[3];
        vtx[8]  = pos[0];
        vtx[9]  = pos[1];
        vtx[10] = pos[2];
        vtx[11] = pos[3];

        vtx[4] -= dx;
        vtx[5] -= dy;
        vtx[8] -= dy;
        vtx[9] += dx;

        col[0]  = 0.95f;
        col[1]  = 0.95f;
        col[2]  = 0.95f;
        col[3]  = 1.0f;
        col[4]  = 0.95f;
        col[5]  = 0.95f;
        col[6]  = 0.95f;
        col[7]  = 0.0f;
        col[8]  = 0.95f;
        col[9]  = 0.95f;
        col[10] = 0.95f;
        col[11] = 0.0f;

        vtx = (f32 *)(base + 0x1a0);
        col = (f32 *)(base + 0x260);

        pos[0] += 0.003f; /* 0x3b449ba6 */
        pos[1] += 0.003f;
    }

    for (i = 0; i < 12; i++) {
        col[0] = 0.0f;
        col[1] = 0.0f;
        col[2] = 0.0f;
        col += 4;
    }
}
