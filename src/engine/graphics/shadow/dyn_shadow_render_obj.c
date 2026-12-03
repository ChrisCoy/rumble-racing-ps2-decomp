#include "ps2types.h"

extern void dyn_shadow_select_lod(void *view, void *world_pos);
extern u32 dyn_shadow_collect_quads(f32 radius, f32 scale, void *view, void *world_pos);
extern void dyn_shadow_begin_ot(void);
extern void dyn_shadow_render_pass(f32 radius, void *render_obj, void *view, void *mtx, void *world_pos);
extern void dyn_shadow_flush_and_draw(u8 *view);

/*
 * dyn_shadow_render_obj (@orig func_001B5BF0)
 *
 * Transforms `render_obj`'s local center by `mtx`, checks dynamic shadow
 * visibility via func_001B4EA0, and if visible renders its projected shadow.
 */
void dyn_shadow_render_obj(f32 scale, void *render_obj, void *view, void *mtx)
{
    u128 world_pos;
    f32 radius;

    ps2_vmul_mat4x4_v4((f32 *)&world_pos, (const f32 *)mtx, (const f32 *)render_obj);
    radius = *(f32 *)(*(int *)((u8 *)render_obj + 0x10) + 0x58);

    dyn_shadow_select_lod(view, &world_pos);

    if ((u8)dyn_shadow_collect_quads(radius, scale, view, &world_pos) != 0) {
        dyn_shadow_begin_ot();
        dyn_shadow_render_pass(radius, render_obj, view, mtx, &world_pos);
        dyn_shadow_flush_and_draw((u8 *)view);
    }
}
