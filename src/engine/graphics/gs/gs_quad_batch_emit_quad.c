/* @orig func_001562A0 0x001562A0 */
#include "ps2types.h"

/*
 * Global variables accessed via GP relative offsets:
 * 0x3b4($gp) -> D_001F1AA4 (s32 / current buffer index or offset)
 * 0x490($gp) -> D_001F1B80 (u32* / pointer to packet / DMA buffer)
 * 0x3b8($gp) -> D_001F1AA8 (u8 flag)
 */
extern s32 D_001F1AA4;
extern u32 *D_001F1B80;
extern u8 D_001F1AA8;

struct VertexSource {
    s32 x;
    s32 y;
    s32 z;
    f32 w;
    s32 pad;
};

/*
 * func_001562A0
 *
 * Emits a textured quad or packet (52 words / 0x34 words) into the command buffer
 * given a vertex pool (param_1) and 4 vertex indices (param_2).
 */
void gs_quad_batch_emit_quad(struct VertexSource *verts, s32 *indices, u32 r, u32 g, u32 b, u32 a)
{
    s32 idx = D_001F1AA4;
    u32 *buf = D_001F1B80;
    s32 check = idx + 100;

    if (check < 0) {
        check += 3;
    }
    if ((check >> 2) >= 0x1389) {
        return;
    }

    buf[idx + 0] = 0x8004;
    {
        u32 flag = (D_001F1AA8 != 0) ? 1 : 0;
        buf[idx + 1] = (((flag << 4) | 0x4c) << 15) | 0x30004000;
    }
    buf[idx + 2] = 0x412;
    buf[idx + 3] = 0;

    r &= 0xff;
    g &= 0xff;
    b &= 0xff;
    a &= 0xff;

    /* Vertex 0: UV = (0.0, 0.0) */
    {
        f32 w0 = verts[indices[0]].w;
        f32 zero = 0.0f;
        f32 uv0 = zero * w0;
        ((f32 *)buf)[idx + 4] = uv0;
        ((f32 *)buf)[idx + 5] = uv0;
        ((f32 *)buf)[idx + 6] = w0;
        buf[idx + 7] = 0;
        buf[idx + 8] = r;
        buf[idx + 9] = g;
        buf[idx + 10] = b;
        buf[idx + 11] = a;
        buf[idx + 12] = verts[indices[0]].x << 4;
        buf[idx + 13] = verts[indices[0]].y << 4;
        buf[idx + 14] = verts[indices[0]].z << 4;
        buf[idx + 15] = 0;
    }

    /* Vertex 1: UV = (1.0, 0.0) */
    {
        f32 w1 = verts[indices[1]].w;
        f32 one = 1.0f;
        f32 zero = 0.0f;
        ((f32 *)buf)[idx + 16] = one * w1;
        ((f32 *)buf)[idx + 17] = zero * w1;
        ((f32 *)buf)[idx + 18] = w1;
        buf[idx + 19] = 0;
        buf[idx + 20] = r;
        buf[idx + 21] = g;
        buf[idx + 22] = b;
        buf[idx + 23] = a;
        buf[idx + 24] = verts[indices[1]].x << 4;
        buf[idx + 25] = verts[indices[1]].y << 4;
        buf[idx + 26] = verts[indices[1]].z << 4;
        buf[idx + 27] = 0;
    }

    /* Vertex 2: UV = (0.0, 1.0) */
    {
        f32 w2 = verts[indices[2]].w;
        f32 zero = 0.0f;
        f32 one = 1.0f;
        ((f32 *)buf)[idx + 28] = zero * w2;
        ((f32 *)buf)[idx + 29] = one * w2;
        ((f32 *)buf)[idx + 30] = w2;
        buf[idx + 31] = 0;
        buf[idx + 32] = r;
        buf[idx + 33] = g;
        buf[idx + 34] = b;
        buf[idx + 35] = a;
        buf[idx + 36] = verts[indices[2]].x << 4;
        buf[idx + 37] = verts[indices[2]].y << 4;
        buf[idx + 38] = verts[indices[2]].z << 4;
        buf[idx + 39] = 0;
    }

    /* Vertex 3: UV = (1.0, 1.0) */
    {
        f32 w3 = verts[indices[3]].w;
        f32 one = 1.0f;
        f32 uv3 = one * w3;
        ((f32 *)buf)[idx + 40] = uv3;
        ((f32 *)buf)[idx + 41] = uv3;
        ((f32 *)buf)[idx + 42] = w3;
        buf[idx + 43] = 0;
        buf[idx + 44] = r;
        buf[idx + 45] = g;
        buf[idx + 46] = b;
        buf[idx + 47] = a;
        buf[idx + 48] = verts[indices[3]].x << 4;
        buf[idx + 49] = verts[indices[3]].y << 4;
        buf[idx + 50] = verts[indices[3]].z << 4;
        buf[idx + 51] = 0;
    }

    D_001F1AA4 = idx + 0x34;
}
