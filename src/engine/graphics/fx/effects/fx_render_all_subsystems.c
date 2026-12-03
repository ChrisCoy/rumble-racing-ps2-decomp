/* @orig func_00135780 0x00135780 */
#include "ps2types.h"

extern void gs_ot_select_layer(s32 a0);
extern void gs_ot_set_mode(u8, f32);
extern void gs_ot_add_copy(u32, s32);
extern void render_flush_dirty_state(void);
extern void phys_world_reset(void);
extern void gfx_draw_debug_bars(void);
extern void gs_quad_batch_push_state_a(void);
extern void gs_quad_batch_push_state_b(void);
extern u32 gs_quad_batch_begin(void);
extern void gs_quad_batch_end(void);
extern void fx_tube_render(s32 a0);
extern void fx_spark_render_all(void);
extern void fx_burst_render_all(void);
extern void fx_trail_render_all(void);
extern void fx_ring_render_all(void);
extern void fx_mesh_grid_sys_render(void);
extern void debris_render_all(void);
extern void fx_orbit_render_all(void);
extern void fx_wave_render_all(void);

/* Initializes race/scene subsystems and flushes GS packet buffer state. */
void fx_render_all_subsystems(void) {
    u32 base;
    s32 p;

    p = *(s32 *)(GP32(-0x6648) + 0x2344);
    gs_ot_select_layer(p - 1);
    gs_ot_set_mode(2, 0.0f);
    gs_quad_batch_begin();
    gs_quad_batch_push_state_a();
    gs_quad_batch_push_state_b();
    gs_quad_batch_end();
    if (GP32(0xff0) != 0) {
        fx_tube_render(GP32(0xff0));
    }
    phys_world_reset();
    gfx_draw_debug_bars();
    fx_burst_render_all();
    fx_trail_render_all();
    fx_ring_render_all();
    fx_spark_render_all();
    fx_mesh_grid_sys_render();
    debris_render_all();
    fx_orbit_render_all();
    fx_wave_render_all();

    base = GP32(-0x7b50);
    *(u8 *)(base + 0x2a4) &= 0xfe;
    *(u64 *)(base + 0x330) |= 0x1000;
    *(u8 *)(base + 0x364) &= 0xfe;
    *(u64 *)(base + 0x3f0) |= 0x1000;
    render_flush_dirty_state();

    base = GP32(-0x7b50);
    if (*(s32 *)(base + 0x608) != 0) {
        gs_ot_add_copy(*(u32 *)(base + 0x574), *(s32 *)((u8 *)(base) + 0x608));
        base = GP32(-0x7b50);
        *(s32 *)(base + 0x610) += *(s32 *)(base + 0x608);
        base = GP32(-0x7b50);
        *(s32 *)(base + 0x574) = *(s32 *)(base + 0x570) + *(s32 *)(base + 0x614) * 160000 + (*(s32 *)(base + 0x610) << 4);
        base = GP32(-0x7b50);
        *(s32 *)(base + 0x608) = 0;
    }
}
