/* @orig func_001AEC40 0x001AEC40 */
#include "ps2types.h"

/*
 * func_001AEC40
 *
 * Configures state structures, optionally copies or initializes color/vector parameters,
 * builds a vertex array on the stack from position and size floats (param_1..param_4),
 * and issues a draw command via func_0016FD80.
 */

struct StateA {
    u8 pad0[0x280];
    u64 field_280;      /* 0x280 */
    u8 pad288[0xa8];
    u64 field_330;      /* 0x330 */
    u8 pad338[0x8];
    u64 field_340;      /* 0x340 */
    u8 pad348[0xa8];
    u64 field_3f0;      /* 0x3f0 */
    u8 pad3f8[0x178];
    u32 field_570;      /* 0x570 */
    u32 field_574;      /* 0x574 */
    u8 pad578[0x18];
    u64 field_590;      /* 0x590 */
    u8 pad598[0x8];
    u8 field_5a0;       /* 0x5a0 */
    u8 pad5a1[0x5f];
    u64 field_600;      /* 0x600 */
    u32 field_608;      /* 0x608 */
    u8 pad60c[0x4];
    u32 field_610;      /* 0x610 */
    u32 field_614;      /* 0x614 */
};

struct StateB {
    u8 pad0[0x90];
    u32 field_90;       /* 0x90 */
    u8 pad94[0x2c];
    f32 color[4];       /* 0xc0, 0xc4, 0xc8, 0xcc */
};

struct Vertex {
    f32 x;
    f32 y;
    f32 z;
    f32 w;
};

extern struct StateA *g_render_state; /* -0x7b50($gp) */
extern struct StateB *g_prim_ctx; /* -0x6640($gp) */

extern void render_flush_dirty_state(void); /* func_0012DF70 */
extern void gs_ot_add_copy(u32, s32); /* func_0012C340 */
extern void prim_draw(s32, struct Vertex *, s32, s32, s32); /* func_0016FD80 */

void gfx_draw_quad_solid(f32 x, f32 y, f32 width, f32 height, f32 *color) {
    struct Vertex vertices[2] __attribute__((aligned(16)));
    struct StateA *a = g_render_state;
    struct StateB *b;

    a->field_590 = 0x40;
    a->field_5a0 &= ~1;
    a->field_600 |= 0x20000;
    a->field_280 = 0x44;
    a->field_330 |= 0x40000;
    a->field_340 = 0x44;
    a->field_3f0 |= 0x40000;

    render_flush_dirty_state();

    if (a->field_608 != 0) {
        gs_ot_add_copy((u32)a->field_574, *(s32 *)((u8 *)a + 0x608));
        a->field_610 += a->field_608;
        a->field_574 = a->field_570 + a->field_614 * 160000 + a->field_610 * 16;
        a->field_608 = 0;
    }

    b = g_prim_ctx;
    b->field_90 = 0;

    if (color == NULL) {
        b->color[0] = 0.5f;
        b->color[1] = 0.5f;
        b->color[2] = 0.5f;
        b->color[3] = 1.0f;
    } else {
        b->color[0] = color[0];
        b->color[1] = color[1];
        b->color[2] = color[2];
        b->color[3] = color[3];
    }

    vertices[0].x = x;
    vertices[0].y = y;
    vertices[0].z = 1.0f;
    vertices[0].w = 1.0f;

    vertices[1].x = x + width;
    vertices[1].y = y + height;
    vertices[1].z = 1.0f;
    vertices[1].w = 1.0f;

    prim_draw(6, vertices, 0, 0, 2);
}
