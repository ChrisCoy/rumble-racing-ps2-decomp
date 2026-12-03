/* @orig func_001C76E0 0x001C76E0 */
#include "ps2types.h"

extern void text_set_clip_from_cam(u32 a0); /* func_0012B830 */
extern void gs_ot_select_layer(s32 a0); /* func_0012C1B0 */
extern void gs_ot_set_layer_offset(u32 a0); /* func_0012C1F0 */
extern void gs_ot_set_mode(u8, f32); /* func_0012C270 */
extern void gs_ot_add_copy(u32, s32); /* func_0012C340 */
extern void render_flush_dirty_state(void); /* func_0012DF70 */
extern void fx_render_scene_pass(void *a0); /* func_00134C40 */
extern void fx_render_all_subsystems(void *a0); /* func_00135780 */
extern void car_set_meshes_flag_24(s32 a0, s32 a1); /* func_00139740 */
extern void camera_set_current(u32 a0); /* func_00154A20 */
extern void camera_set_model_matrix(u32 a0, s32 a1); /* func_00154E30 */
extern void track_render_world(void *a0, u32 a1); /* func_00161DC0 */
extern void track_collect_visible_lights(void *a0); /* func_00162290 */
extern void scene_select_view(s32 a0); /* func_0016B0F0 */
extern void scene_vis_draw_sectors(void *a0, u32 a1, u32 a2); /* func_0016F6C0 */
extern void prim_set_viewport_from_cam(u32 a0); /* func_001703C0 */
extern void particle_sys_render(void *a0); /* func_001B6C70 */
extern void env_rt_render_pass(void); /* func_001BD270 */
extern void env_rt_render_overlay(void); /* func_001BD2E0 */
extern void fx_ribbon_update_all(u32 a0, u32 a1); /* func_001BE660 */
extern void fx_ribbon_render_all(u32 a0); /* func_001BF100 */
extern void gfx_setup_interlace_frame(u32 a0); /* func_001C4E90 */
extern void frontend_cam_update(s32 a0, s32 a1, s32 a2); /* func_001C51F0 */

/* The original keeps the car pointer in $s0, a1 / the loop index in $s1 and a0 in $s2, and its callee 0016F6C0 saves
 * them in the stack slots that 00168580 later copies uninitialised into 001F0B00 / the draw packets. Register variables
 * keep those values, and save[] reproduces this function's own sq slots (s0@0, s1@0x10, s2@0x20, ra@0x30). */
register u32 *r_s0 __asm__("$16");
register s32 r_s1 __asm__("$17");
register s32 r_s2 __asm__("$18");
register u64 r_ra __asm__("$31");
register u64 r_gp __asm__("$28");
/* $gp through a register variable: GP32() is a constant address in the full build and GCC would keep parts of it in extra
 * callee-saved registers, growing the frame. */
#define G32(off)  (*(volatile u32 *)((u32)r_gp + (off)))
#define GF32(off) (*(volatile f32 *)((u32)r_gp + (off)))
/* a * 0x57E50 without a lui constant, for the same reason (the empty asm keeps GCC from folding the shift back) */
static inline u32 mul_57E50(u32 a)
{
    u32 v = a * 0x57E5;
    __asm__("" : "+r"(v));
    return v << 4;
}

/* a * 160000 = (a * 625) << 8, same idea */
static inline u32 mul_160000(u32 a)
{
    u32 v = a * 625;
    __asm__("" : "+r"(v));
    return v << 8;
}

/* A float constant built from its bits, so GCC does not keep the address of a constant-pool entry in a stack slot */
static inline f32 f32_const(u32 bits)
{
    union { u32 u; f32 f; } c;
    __asm__("" : "+r"(bits));
    c.u = bits;
    return c.f;
}

/* Renders or initializes player viewport, camera LOD scaling, and scissor bounds. */
void frontend_render_3d_scene(s32 a0, s32 a1, s32 a2) {
    volatile u64 save[8];

    save[0] = (u64)(u32)r_s0;
    save[1] = 0;
    save[2] = (u64)(s64)r_s1;
    save[3] = 0;
    save[4] = (u64)(s64)r_s2;
    save[5] = 0;
    save[6] = r_ra;
    save[7] = 0;
    r_s2 = a0;
    r_s1 = a1;

    if (a2 != 0) {
        u32 cam_obj;
        u32 count;
        f32 scale, f4;
        u32 v_ptr;
        u32 base;
        u64 scis;

        scene_select_view(r_s2);
        camera_set_current(*(u32 *)(G32(0x120c) + (r_s2 << 2) + 0xd8));
        r_s0 = (u32 *)(G32(-0x6648) + r_s2 * 0x119c + 8);

        for (r_s1 = 0; r_s1 < 3; r_s1++) {
            u32 entry = G32(0x120c) + r_s1 * 20;
            if (*(s32 *)(entry + 0x738) != 0) {
                s32 id = *(s32 *)(entry + 0x73c);
                if (id == *(s32 *)(G32(0x120c) + (r_s2 << 2) + 0x780)) {
                    car_set_meshes_flag_24(id, 0);
                } else {
                    car_set_meshes_flag_24(id, 1);
                }
            }
        }

        cam_obj = *(u32 *)(G32(-0x6648) + 4);
        count = G32(0x342c);
        f4 = 0.015f * *(f32 *)(*(u32 *)cam_obj + 0x468);
        if (count < 0x4c) {
            scale = 1.0f;
        } else {
            u32 c = (count < 0x65) ? count : 0x64;
            u32 diff = c - 0x4b;
            scale = 1.0f - 0.024f * (f32)diff;
        }

        if (GF32(-0xe24) > 0.0f) {
            f32 f2 = GF32(-0xe24);
            f32 alt;
            if (f2 > 1.0f) {
                f2 = 1.0f;
            }
            alt = 1.0f - 0.6f * f2;
            if (alt < scale) {
                scale = alt;
            }
        }

        f4 *= scale;
        *(f32 *)(cam_obj + 0x1184) = f4;
        *(f32 *)(cam_obj + 0x1190) = 1.0f / f4;
        for (r_s1 = 1; r_s1 < 3; r_s1++) {
            u32 p = cam_obj + (r_s1 << 2);
            *(f32 *)(p + 0x1184) = 2.0f * *(f32 *)(p + 0x1180);
        }

        G32(0x33a0) = 0x241a40;
        *(u32 *)(G32(0x33a0) + 0x1e00) = 0;
        camera_set_model_matrix(*(u32 *)(G32(0x120c) + (r_s2 << 2) + 0xd8), 0);
        gs_ot_select_layer(0);
        gs_ot_set_layer_offset(*(u32 *)(*(u32 *)(G32(-0x6648) + 4) + 0xcd0));
        gfx_setup_interlace_frame(*(u32 *)(G32(0x120c) + (r_s2 << 2) + 0xd8));
        gs_ot_select_layer(0);
        gs_ot_set_mode(1, 0.0f);

        v_ptr = *r_s0;
        {
            f32 one = f32_const(0x3F800000);
            f32 f_h = *(f32 *)(v_ptr + 0x43c) / 2.0f;
            f32 f_y1 = (f_h + *(f32 *)(v_ptr + 0x44c)) - one;
            f32 f_x0 = *(f32 *)(v_ptr + 0x438);
            f32 f_x1 = (f_x0 + *(f32 *)(v_ptr + 0x428)) - one;
            scis = ((u64)(s64)(s32)f_x0) |
                   ((u64)(s64)(s32)f_x1 << 16) |
                   ((u64)(s64)(s32)f_h << 32) |
                   ((u64)(s64)(s32)f_y1 << 48);
        }

        base = G32(-0x7b50);
        *(u64 *)(base + 0x290) = scis;
        *(u64 *)(base + 0x330) |= 0x400;
        *(u64 *)(base + 0x350) = scis;
        *(u64 *)(base + 0x3f0) |= 0x400;
        render_flush_dirty_state();

        base = G32(-0x7b50);
        if (*(s32 *)(base + 0x608) != 0) {
            gs_ot_add_copy(*(u32 *)(base + 0x574), *(s32 *)((u8 *)(base) + 0x608));
            base = G32(-0x7b50);
            *(s32 *)(base + 0x610) += *(s32 *)(base + 0x608);
            base = G32(-0x7b50);
            *(s32 *)(base + 0x574) = *(s32 *)(base + 0x570) + (s32)mul_160000(*(u32 *)(base + 0x614)) + (*(s32 *)(base + 0x610) << 4);
            *(s32 *)(G32(-0x7b50) + 0x608) = 0;
        }

        text_set_clip_from_cam(*r_s0);
        prim_set_viewport_from_cam(*r_s0);
    } else {
        u32 g_base;
        r_s0 = (u32 *)(G32(-0x6648) + r_s2 * 0x119c + 8);
        frontend_cam_update(r_s2, r_s1, 2);
        scene_select_view(r_s2);
        fx_render_all_subsystems(r_s0);
        fx_render_scene_pass(r_s0);
        frontend_cam_update(r_s2, r_s1, 0);
        fx_render_all_subsystems(r_s0);
        fx_render_scene_pass(r_s0);
        track_render_world(r_s0, *r_s0);
        scene_vis_draw_sectors(r_s0 + 1, *r_s0, *(u32 *)G32(-0x6648));

        g_base = G32(-0x3e08);
        *(s32 *)(g_base + 4) = r_s2;
        g_base = G32(-0x3e08);
        *(u32 *)(g_base + 8) = *(u32 *)g_base + mul_57E50(r_s2);
        *(u32 *)(*(u32 *)(G32(-0x3e08) + 8) + 0x57e40) = 0;

        track_collect_visible_lights(r_s0 + 1);
        fx_ribbon_update_all(*r_s0, G32(0xbc4));

        g_base = G32(-0x3e08);
        *(s32 *)(g_base + 4) = r_s2;
        g_base = G32(-0x3e08);
        *(u32 *)(g_base + 8) = *(u32 *)g_base + mul_57E50(r_s2);

        fx_ribbon_render_all(*r_s0);
        particle_sys_render(r_s0);
        *(u32 *)(G32(0x33a0) + 0x1e00) = 0;
        env_rt_render_overlay();
        env_rt_render_pass();
    }
    r_s0 = (u32 *)(u32)save[0];
    r_s1 = (s32)save[2];
    r_s2 = (s32)save[4];
    r_ra = save[6];
}
