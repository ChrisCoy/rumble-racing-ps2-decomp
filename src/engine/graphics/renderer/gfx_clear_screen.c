/* @orig func_0019FD00 0x0019FD00 */
#include "ps2types.h"

/* Forward declarations */
extern void gs_ot_set_layer_offset(s32);
extern void gs_ot_select_layer(s32);
extern void gs_ot_set_mode(u8, f32);
extern void prim_set_viewport(s32, s32, s32, s32);
extern void render_flush_dirty_state(void);
extern void gs_ot_add_copy(u32, s32);
extern void prim_draw(s32, void *, s32, s32, s32);

extern u8 *g_prim_ctx; /* gp - 0x6640 */
extern u8 *g_render_state; /* gp - 0x7b50 */

/**
 * gfx_clear_screen - clear the 512x224 framebuffer and Z-buffer with solid color (r, g, b) via prim_draw.
 *
 * 3 callers (func_00167C20, func_00183750, func_00183B50).
 * @orig func_0019FD00
 */
void gfx_clear_screen(f32 x, f32 y, f32 z) {
    f32 verts[8] __attribute__((aligned(16)));
    f32 color[4] __attribute__((aligned(16)));
    u8 *gp7b50;
    u8 *gp99c0;
    u8 *pObj;
    u64 packed_dims;
    s32 pending;
    s32 h;

    gs_ot_set_layer_offset(0);
    gs_ot_select_layer(0);
    gs_ot_set_mode(1, 0.0f);

    gp99c0 = *(u8 **)&g_prim_ctx;
    *(s32 *)(gp99c0 + 0x90) = 0;

    gp7b50 = *(u8 **)&g_render_state;
    *(u64 *)(gp7b50 + 0x590) = 0;
    *(u8 *)(gp7b50 + 0x5a0) &= ~1;
    *(u64 *)(gp7b50 + 0x600) |= 0x20000;

    *(u64 *)(gp7b50 + 0x2c0) = 0x3180a;
    *(u64 *)(gp7b50 + 0x330) |= 0x2000000;

    pObj = gp7b50 + 0x340;
    *(u64 *)(pObj + 0x40) = 0x3180a;
    *(u64 *)(pObj + 0xb0) |= 0x2000000;

    /* Pack viewport/scissor dimensions: (int)511.0f << 16, (int)223.0f << 48 */
    packed_dims = ((u64)(s32)(f32)511.0f << 16) | ((u64)(s32)(f32)223.0f << 48);
    *(u64 *)(gp7b50 + 0x290) = packed_dims;
    *(u64 *)(gp7b50 + 0x330) |= 0x400;

    *(u64 *)(pObj + 0x10) = packed_dims;
    *(u64 *)(pObj + 0xb0) |= 0x400;

    prim_set_viewport(0, 0, 0x200, 0x1c0);
    render_flush_dirty_state();

    gp7b50 = *(u8 **)&g_render_state;
    pending = *(s32 *)(gp7b50 + 0x608);
    if (pending != 0) {
        gs_ot_add_copy(*(s32 *)(gp7b50 + 0x574), *(s32 *)((u8 *)(gp7b50) + 0x608));
        *(s32 *)(gp7b50 + 0x610) += pending;
        h = *(s32 *)(gp7b50 + 0x614);
        *(s32 *)(gp7b50 + 0x574) = *(s32 *)(gp7b50 + 0x570) + (h * 160000) + (*(s32 *)(gp7b50 + 0x610) * 16);
        *(s32 *)(gp7b50 + 0x608) = 0;
    }

    verts[0] = 0.0f;
    verts[1] = 0.0f;
    verts[2] = 0.0f;
    verts[3] = 1.0f;
    verts[4] = 1.0f;
    verts[5] = 1.0f;
    verts[6] = 0.0f;
    verts[7] = 1.0f;

    color[0] = x;
    color[1] = y;
    color[2] = z;
    color[3] = 1.0f;

    gp99c0 = *(u8 **)&g_prim_ctx;
    *(f32 *)(gp99c0 + 0xc0) = color[0];
    *(f32 *)(gp99c0 + 0xc4) = color[1];
    *(f32 *)(gp99c0 + 0xc8) = color[2];
    *(f32 *)(gp99c0 + 0xcc) = 1.0f;

    prim_draw(6, verts, 0, 0, 2);

    gp7b50 = *(u8 **)&g_render_state;
    *(u64 *)(gp7b50 + 0x2c0) = 0x5180a;
    *(u64 *)(gp7b50 + 0x330) |= 0x2000000;

    pObj = gp7b50 + 0x340;
    *(u64 *)(pObj + 0x40) = 0x5180a;
    *(u64 *)(pObj + 0xb0) |= 0x2000000;

    render_flush_dirty_state();

    gp7b50 = *(u8 **)&g_render_state;
    pending = *(s32 *)(gp7b50 + 0x608);
    if (pending != 0) {
        gs_ot_add_copy(*(s32 *)(gp7b50 + 0x574), *(s32 *)((u8 *)(gp7b50) + 0x608));
        *(s32 *)(gp7b50 + 0x610) += pending;
        h = *(s32 *)(gp7b50 + 0x614);
        *(s32 *)(gp7b50 + 0x574) = *(s32 *)(gp7b50 + 0x570) + (h * 160000) + (*(s32 *)(gp7b50 + 0x610) * 16);
        *(s32 *)(gp7b50 + 0x608) = 0;
    }
}
