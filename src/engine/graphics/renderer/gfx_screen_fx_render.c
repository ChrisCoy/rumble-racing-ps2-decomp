/* @orig func_001BF1E0 0x001BF1E0 */
#include "ps2types.h"

/* Forward declarations of callees */
extern void gs_ot_select_layer(s32);
extern void gs_ot_set_layer_offset(s32);
extern void gs_ot_set_mode(u8, f32);
extern void gs_ot_add_copy(u32, s32);
extern void render_flush_dirty_state(void);
extern void prim_draw(s32, void *, s32, s32, s32);
extern void prim_set_viewport(s32, s32, s32, s32);

/* External data */
extern void *g_scene_mgr;
extern u8 *g_render_state;
extern void *D_001ED8EC;
extern u8 *g_prim_ctx;

struct Vertex2D {
    f32 u, v;
    u32 color;
    u32 pad;
};

/*
 * func_001BF1E0
 * Configures rendering context and texture coordinates, updates state buffers,
 * uploads vertex data to the stack, and submits primitive batches.
 */
void gfx_screen_fx_render(s32 use_tex, f32 alpha)
{
    f32 u0, v0, u1, v1;
    u64 packed_alpha;
    struct Vertex2D verts[2] __attribute__((aligned(16)));
    u8 *ctx = g_render_state;
    u8 *ctx2 = ctx + 0x280 + 0xc0; /* 0x340 */

    if (use_tex != 0) {
        struct {
            u8 pad[0x428];
            f32 w;      /* 0x428 */
            f32 h;      /* 0x42c */
            u8 pad2[8];
            f32 x;      /* 0x438 */
            f32 y;      /* 0x43c */
        } *tex = **(void ***)((u8 *)g_scene_mgr + 4);

        u0 = 0.001953125f * tex->x;
        u1 = 0.001953125f * (tex->x + tex->w);
        v0 = 0.002232143f * tex->y;
        v1 = 0.002232143f * (tex->y + tex->h);
        gs_ot_select_layer(1);
    } else {
        u0 = 0.0f;
        u1 = 1.0f;
        v0 = 0.0f;
        v1 = 1.0f;
        gs_ot_set_layer_offset(0);
        gs_ot_select_layer(1);
    }

    gs_ot_set_mode(2, 0.0f);

    *(u8 *)(ctx + 0x2a4) = (*(u8 *)(ctx + 0x2a4) & ~1) | 1;
    *(u64 *)(ctx + 0x330) |= 0x1000;
    *(u8 *)(ctx2 + 0x24) = (*(u8 *)(ctx2 + 0x24) & ~1) | 1;
    *(u64 *)(ctx2 + 0xb0) |= 0x1000;

    *(u64 *)(ctx + 0x2c0) = 0x3180b;
    *(u64 *)(ctx + 0x330) |= 0x2000000;
    *(u64 *)(ctx2 + 0x40) = 0x3180b;
    *(u64 *)(ctx2 + 0xb0) |= 0x2000000;

    *(u64 *)(ctx + 0x590) = 0x40;
    *(u8 *)(ctx + 0x5a0) &= ~1;
    *(u64 *)(ctx + 0x600) |= 0x20000;

    packed_alpha = ((u64)(s32)(alpha * 255.0f) << 32) | 0x64;
    *(u64 *)(ctx + 0x280) = packed_alpha;
    *(u64 *)(ctx + 0x330) |= 0x40000;
    *(u64 *)(ctx2 + 0x00) = packed_alpha;
    *(u64 *)(ctx2 + 0xb0) |= 0x40000;

    verts[0].u = u0;
    verts[0].v = v0;
    verts[0].color = 0x3f800000;
    verts[0].pad = 0x3f800000;
    verts[1].u = u1;
    verts[1].v = v1;
    verts[1].color = 0x3f800000;
    verts[1].pad = 0x3f800000;

    prim_set_viewport(0, 0, 0x200, 0x1c0);

    if ((u8 *)D_001ED8EC + 0x10 == NULL) {
        *(u32 *)(g_prim_ctx + 0xc0) = 0x3f000000;
        *(u32 *)(g_prim_ctx + 0xc4) = 0x3f000000;
        *(u32 *)(g_prim_ctx + 0xc8) = 0x3f000000;
        *(u32 *)(g_prim_ctx + 0xcc) = 0x3f800000;
    } else {
        *(u128 *)(g_prim_ctx + 0xc0) = *(u128 *)((u8 *)D_001ED8EC + 0x10);
    }

    *(u32 *)(g_prim_ctx + 0x90) = 0;
    render_flush_dirty_state();

    if (*(s32 *)(ctx + 0x608) != 0) {
        gs_ot_add_copy(*(u32 *)(ctx + 0x574), *(s32 *)((u8 *)(ctx) + 0x608));
        *(s32 *)(ctx + 0x610) += *(s32 *)(ctx + 0x608);
        *(s32 *)(ctx + 0x574) = *(s32 *)(ctx + 0x570) +
                                *(s32 *)(ctx + 0x614) * 160000 +
                                *(s32 *)(ctx + 0x610) * 16;
        *(s32 *)(ctx + 0x608) = 0;
    }

    prim_draw(6, verts, 0, 0, 2);

    *(u8 *)(ctx + 0x2a4) = (*(u8 *)(ctx + 0x2a4) & ~1);
    *(u64 *)(ctx + 0x330) |= 0x1000;
    *(u8 *)(ctx2 + 0x24) = (*(u8 *)(ctx2 + 0x24) & ~1);
    *(u64 *)(ctx2 + 0xb0) |= 0x1000;

    *(u64 *)(ctx + 0x2c0) = 0x5180b;
    *(u64 *)(ctx + 0x330) |= 0x2000000;
    *(u64 *)(ctx2 + 0x40) = 0x5180b;
    *(u64 *)(ctx2 + 0xb0) |= 0x2000000;

    render_flush_dirty_state();

    if (*(s32 *)(ctx + 0x608) != 0) {
        gs_ot_add_copy(*(u32 *)(ctx + 0x574), *(s32 *)((u8 *)(ctx) + 0x608));
        *(s32 *)(ctx + 0x610) += *(s32 *)(ctx + 0x608);
        *(s32 *)(ctx + 0x574) = *(s32 *)(ctx + 0x570) +
                                *(s32 *)(ctx + 0x614) * 160000 +
                                *(s32 *)(ctx + 0x610) * 16;
        *(s32 *)(ctx + 0x608) = 0;
    }
}
