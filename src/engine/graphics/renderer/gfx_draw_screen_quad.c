/* @orig func_00153580 0x00153580 */
#include "ps2types.h"

struct Vertex {
    s32 x;
    s32 y;
    s32 u;
    s32 v;
    s32 pad;
};

struct Quadword {
    u64 lo;
    u64 hi;
};

extern u8 *g_render_state;
extern struct Quadword D_001EAB30;

extern void render_flush_dirty_state(void);
extern void gs_ot_add_copy(u32, s32);
extern u32 gs_quad_batch_begin(void);
extern void gs_quad_batch_end(void);
extern void gs_quad_batch_emit_quad(struct Vertex *verts, struct Quadword *qword, u32 a0, u32 a1, u32 a2, u32 a3);

/*
 * Sets up a textured 2D quad at the given screen coordinates, configures graphics
 * state registers, flushes the draw pipeline, and invokes the rendering routine.
 */
void gfx_draw_screen_quad(u32 a0, u32 a1, u32 a2, s32 posX, s32 posY, s32 width, s32 height) {
    struct Vertex verts[4];
    struct Quadword temp_qword;
    s32 top;
    s32 h;
    s32 i;
    u8 *state;

    // Load 128-bit constant quadword onto stack
    temp_qword = D_001EAB30;

    top = (posY * 5) / 8 + 0x792;
    h = (height * 5) / 8;

    for (i = 0; i < 4; i++) {
        verts[i].u = -1;
        verts[i].v = 0;
    }

    verts[0].x = posX + 0x708;
    verts[0].y = top;

    verts[1].x = verts[0].x;
    verts[1].y = top + h;

    verts[2].x = verts[0].x + width;
    verts[2].y = top;

    verts[3].x = verts[0].x + width;
    verts[3].y = top + h;

    state = g_render_state;
    state[0x2a4] = (state[0x2a4] & ~1) | 1;
    *(u64 *)(state + 0x330) |= 0x1000;
    state[0x364] = (state[0x364] & ~1) | 1;
    *(u64 *)(state + 0x3f0) |= 0x1000;
    *(u64 *)(state + 0x590) = 0x248;
    state[0x5a0] &= ~1;
    *(u64 *)(state + 0x600) |= 0x20000;
    *(u64 *)(state + 0x280) = 0x48;
    *(u64 *)(state + 0x330) |= 0x40000;
    *(u64 *)(state + 0x340) = 0x48;
    *(u64 *)(state + 0x3f0) |= 0x40000;

    render_flush_dirty_state();

    state = g_render_state;
    if (*(s32 *)(state + 0x608) != 0) {
        gs_ot_add_copy(*(u32 *)(state + 0x574), *(s32 *)((u8 *)(state) + 0x608));
        *(s32 *)(state + 0x610) += *(s32 *)(state + 0x608);
        *(s32 *)(state + 0x574) = *(s32 *)(state + 0x570)
                                + *(s32 *)(state + 0x614) * 160000
                                + *(s32 *)(state + 0x610) * 16;
        *(s32 *)(state + 0x608) = 0;
    }

    gs_quad_batch_begin();
    gs_quad_batch_emit_quad(verts, &temp_qword, a0, a1, a2, 0x80);
    gs_quad_batch_end();

    state = g_render_state;
    state[0x2a4] &= ~1;
    *(u64 *)(state + 0x330) |= 0x1000;
    state[0x364] &= ~1;
    *(u64 *)(state + 0x3f0) |= 0x1000;

    render_flush_dirty_state();

    state = g_render_state;
    if (*(s32 *)(state + 0x608) != 0) {
        gs_ot_add_copy(*(u32 *)(state + 0x574), *(s32 *)((u8 *)(state) + 0x608));
        *(s32 *)(state + 0x610) += *(s32 *)(state + 0x608);
        *(s32 *)(state + 0x574) = *(s32 *)(state + 0x570)
                                + *(s32 *)(state + 0x614) * 160000
                                + *(s32 *)(state + 0x610) * 16;
        *(s32 *)(state + 0x608) = 0;
    }
}
