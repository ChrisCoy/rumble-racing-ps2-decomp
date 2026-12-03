/* @orig func_00166480 0x00166480 */
#include "ps2types.h"

extern void track_env_step_angle(void); /* func_00161D90 */
extern void gfx_begin_viewport_pass(void); /* func_001647C0 */
extern void gfx_render_frame_overlay(void); /* func_001B9C60 */
extern void scene_select_view(s32); /* func_0016B0F0 */
extern void camera_set_current(s32); /* func_00154A20 */
extern void camera_set_model_matrix(s32 obj, s32 mtx);  /* naked asm callee: reads a0 (obj or NULL) and a1 (matrix or NULL) */
extern void gs_ot_set_layer_offset(u32); /* func_0012C1F0 */
extern void gfx_begin_world_pass(s32); /* func_00164590 */
extern void gs_ot_select_layer(s32); /* func_0012C1B0 */
extern void gs_ot_set_mode(u8, f32); /* func_0012C270 */
extern void text_set_clip_from_cam(s32); /* func_0012B830 */
extern void camera_begin_viewport_scissor(s32); /* func_001557E0 */
extern void track_render_world(s32 *, s32); /* func_00161DC0 */
extern void scene_vis_draw_sectors(s32 *, s32, s32); /* func_0016F6C0 */
extern void decal_render_all(s32 *, s32); /* func_001CF7D0 */
extern void fx_render_all_subsystems(void); /* func_00135780 */
extern void scene_render_vis_actors(void); /* func_0016B3F0 */
extern void scene_render_draw_list(void); /* func_0016B4C0 */
extern void fx_render_scene_pass(s32 *); /* func_00134C40 */
extern void track_collect_visible_lights(s32 *); /* func_00162290 */
extern void fx_ribbon_update_all(s32, u32); /* func_001BE660 */
extern void team_marker_render_teammates(s32); /* func_001CD190 */
extern void particle_sys_render(s32 *); /* func_001B6C70 */
extern void gfx_screen_fx_render(s32 use_tex, f32 alpha); /* func_001BF1E0 */
extern void prim_set_viewport_from_cam(s32); /* func_001703C0 */
extern void hud_player_update_and_draw(s32, u32); /* func_001D3D60 */
extern void hud_render_player_overlay(s32); /* func_001B1160 */
extern void gfx_render_screen_feedback_quad(u32, s32); /* func_001BA530 */
extern void hud_draw_splitscreen_divider(s32); /* func_001B0B20 */
extern void fx_ribbon_render_all(s32); /* func_001BF100 */
extern void gfx_render_viewport_fade_quad(u32, u32); /* func_001BA0C0 */
extern void gfx_flush_viewport_scissor(u32, s32); /* func_001BAA00 */
extern void env_rt_render_overlay(void); /* func_001BD2E0 */
extern void env_rt_render_pass(void); /* func_001BD270 */
extern void cam_director_update_fx(s32); /* func_0015D200 */
extern void render_flush_dirty_state(void); /* func_0012DF70 */
extern void gs_ot_add_copy(u32, s32); /* func_0012C340 */
extern void prim_set_viewport(s32, s32, s32, s32); /* func_00170370 */
extern void text_set_clip_rect(s32, s32, s32, s32); /* func_0012B810 */
extern void hud_pause_poll_input(void); /* func_001B2FA0 */
extern void hud_pause_update_options(void); /* func_001B3CD0 */
extern void hud_draw_race_status_overlay(void); /* func_001AF910 */
extern void actor_sweep_destroyed(void); /* func_0016C2C0 */

extern u32 D_001F2110[];
extern u32 D_001F20F0[];
extern u32 D_00243840;
extern s8 D_001F21BC[];
extern u32 D_001F1B98[];

/* The original keeps everything in s0/s1 (48-byte frame) and touches no other callee-saved register: keep GCC
   off them so this frame matches the original depth (deeper code reads stale stack) and callers' values survive. */
register u32 __res_s2 __asm__("$18");
register u32 __res_s3 __asm__("$19");
register u32 __res_s4 __asm__("$20");
register u32 __res_s5 __asm__("$21");
register u32 __res_s6 __asm__("$22");
register u32 __res_s7 __asm__("$23");
register u32 __res_s8 __asm__("$30");
register f32 __res_f20 __asm__("$f20");
register f32 __res_f21 __asm__("$f21");
register f32 __res_f22 __asm__("$f22");
register f32 __res_f23 __asm__("$f23");
register f32 __res_f24 __asm__("$f24");
register f32 __res_f25 __asm__("$f25");
register f32 __res_f26 __asm__("$f26");
register f32 __res_f27 __asm__("$f27");
register f32 __res_f28 __asm__("$f28");
register f32 __res_f29 __asm__("$f29");
register f32 __res_f30 __asm__("$f30");
register f32 __res_f31 __asm__("$f31");

/* -Os keeps this frame at the original 48 bytes (other levels spill more). */
void race_render_frame(void) __attribute__((optimize("Os")));
void race_render_frame(void) {
    s32 i, j;
    u32 *dma_ctrl;
    s32 *mgr;
    s32 *view_ptr;
    s32 *obj1;
    u32 count;
    f32 f1, f2;
    s32 gs_ctx;
    s32 view_obj;
    u64 scissor;
    s32 *sub_mgr;

    for (i = 0; i < 8; i++) {
        D_001F2110[i] = 0;
        D_001F20F0[i] = 0;
    }

    *(s32 *)(GP32(-0x3BF0) + 0x178) += 1;
    track_env_step_angle();
    gfx_begin_viewport_pass();
    gfx_render_frame_overlay();

    dma_ctrl = (u32 *)GP32(-0x3DA0);
    *(u8 *)(dma_ctrl + 4) = 0;
    *(u8 *)(dma_ctrl + 7) = 1;
    dma_ctrl[5] = 0;
    dma_ctrl[6] = 0;
    if (*((u8 *)dma_ctrl + 0x1D) != 0) {
        while ((*(volatile u32 *)0x1000E010 & 0x100) == 0) {
        }
        *((u8 *)dma_ctrl + 0x1D) = 0;
    }
    dma_ctrl[0] = 0;
    dma_ctrl[1] = 0x70000000;
    dma_ctrl[2] = dma_ctrl[1];

    i = 0;
    while (mgr = (s32 *)GP32(-0x6648), i < mgr[0x8D0] && (i != 1 || GP8(0xC98) == 0)) {
        GP32(0x33A0) = 0x241A40;
        view_ptr = mgr + i * 0x467 + 2;
        D_00243840 = 0;
        scene_select_view(i);
        camera_set_current(*view_ptr);

        obj1 = (s32 *)((s32 *)GP32(-0x6648))[1];
        if (GP32(0x342C) < 0x4C) {
            f1 = 1.0f;
        } else {
            count = GP32(0x342C) - 0x4B;
            if (GP32(0x342C) > 100) {
                count = 25;
            }
            f1 = 1.0f - (f32)count * 0.024f;
        }
        f2 = f1;
        if (GPF32(-0xE24) > 0.0f) {
            f2 = 1.0f;
            if (GPF32(-0xE24) <= 1.0f) {
                f2 = GPF32(-0xE24);
            }
            f2 = 1.0f - f2 * 0.6f;
            if (f1 <= f2) {
                f2 = f1;
            }
        }
        f2 = *(f32 *)(*obj1 + 0x468) * 0.015f * f2;
        ((f32 *)obj1)[0x461] = f2;
        ((f32 *)obj1)[0x464] = 1.0f / f2;
        for (j = 1; j < 3; j++) {
            ((f32 *)obj1)[j + 0x461] = ((f32 *)obj1)[j + 0x460] * 2.0f;
        }

        camera_set_model_matrix(*view_ptr, 0);
        gs_ot_set_layer_offset(*(u32 *)(((s32 *)GP32(-0x6648))[1] + 0xCD0));
        gfx_begin_world_pass(*view_ptr);
        gs_ot_select_layer(0);
        gs_ot_set_mode(1, 0.0f);

        gs_ctx = GP32(-0x7B50);
        view_obj = *view_ptr;
        f1 = *(f32 *)(view_obj + 0x43C) / 2.0f;
        scissor = ((u64)(s32)((f1 + *(f32 *)(view_obj + 0x44C)) - 1.0f) << 48) |
                  ((u64)(s32)f1 << 32) |
                  (u64)(s32)*(f32 *)(view_obj + 0x438) |
                  ((u64)(s32)((*(f32 *)(view_obj + 0x438) + *(f32 *)(view_obj + 0x428)) - 1.0f) << 16);
        *(u64 *)(gs_ctx + 0x290) = scissor;
        *(u64 *)(gs_ctx + 0x330) |= 0x400;
        *(u64 *)(gs_ctx + 0x350) = scissor;
        *(u64 *)(gs_ctx + 0x3F0) |= 0x400;

        text_set_clip_from_cam(*view_ptr);
        camera_begin_viewport_scissor(*view_ptr);
        track_render_world(view_ptr, *view_ptr);
        scene_vis_draw_sectors(mgr + i * 0x467 + 3, *view_ptr, *(s32 *)GP32(-0x6648));
        decal_render_all(mgr + i * 0x467 + 3, *view_ptr);
        fx_render_all_subsystems();
        scene_render_vis_actors();
        scene_render_draw_list();
        fx_render_scene_pass(view_ptr);

        sub_mgr = (s32 *)GP32(-0x3E08);
        sub_mgr[1] = i;
        sub_mgr[2] = sub_mgr[0] + i * 0x57E50;
        *(u32 *)(sub_mgr[2] + 360000) = 0;

        track_collect_visible_lights(mgr + i * 0x467 + 3);
        fx_ribbon_update_all(*view_ptr, GP32(0xBC4));

        j = i;
        if (GP32(0x9C8) == 1) {
            j = 0;
        }
        team_marker_render_teammates(j);
        particle_sys_render(view_ptr);
        *(u32 *)(GP32(0x33A0) + 0x1E00) = 0;
        gfx_screen_fx_render(1, *(f32 *)GP32(-0x3E04));

        if ((s32)GP32(0xBC8) > 0x78 && D_001F21BC[i] == 0) {
            gs_ot_select_layer(((s32 *)GP32(-0x6648))[0x8D1] - 1);
            gs_ot_set_mode(2, 0.0f);
            prim_set_viewport_from_cam(*view_ptr);
            text_set_clip_from_cam(*view_ptr);
            hud_player_update_and_draw(i, GP32(0xBC4));
            hud_render_player_overlay(i);
        }

        gfx_render_screen_feedback_quad(GP32(-0x236C) & 1, 1);
        hud_draw_splitscreen_divider(i);

        sub_mgr = (s32 *)GP32(-0x3E08);
        sub_mgr[1] = i;
        sub_mgr[2] = sub_mgr[0] + i * 0x57E50;

        fx_ribbon_render_all(*view_ptr);
        particle_sys_render(view_ptr);
        if (D_001F21BC[i] != 0) {
            gfx_render_viewport_fade_quad(GP32(-0x236C) & 1, D_001F1B98[i]);
        }
        gfx_flush_viewport_scissor(GP32(-0x236C) & 1, 1);
        if (D_001F21BC[i] == 0) {
            *(u32 *)(GP32(0x33A0) + 0x1E00) = 0;
            env_rt_render_overlay();
            env_rt_render_pass();
            particle_sys_render(view_ptr);
        }
        if ((i == 0 || GP32(0x9C8) == 2) && (s8)GP8(0xA55) < 0) {
            cam_director_update_fx(i);
        }
        prim_set_viewport_from_cam(*view_ptr);
        i++;
    }

    dma_ctrl = (u32 *)GP32(-0x3DA0);
    if (*((u8 *)dma_ctrl + 0x1D) != 0) {
        while ((*(volatile u32 *)0x1000E010 & 0x100) == 0) {
        }
        *((u8 *)dma_ctrl + 0x1D) = 0;
    }

    gs_ot_select_layer(((s32 *)GP32(-0x6648))[0x8D1] - 1);
    gs_ot_set_mode(2, 0.0f);

    gs_ctx = GP32(-0x7B50);
    *(u64 *)(gs_ctx + 0x290) = 0x01BF000001FF0000ULL;
    *(u64 *)(gs_ctx + 0x330) |= 0x400;
    *(u64 *)(gs_ctx + 0x350) = 0x01BF000001FF0000ULL;
    *(u64 *)(gs_ctx + 0x3F0) |= 0x400;

    render_flush_dirty_state();
    if (*(s32 *)(GP32(-0x7B50) + 0x608) != 0) {
        gs_ot_add_copy(*(s32 *)(GP32(-0x7B50) + 0x574), *(s32 *)((u8 *)(GP32(-0x7B50)) + 0x608));
        gs_ctx = GP32(-0x7B50);
        *(s32 *)(gs_ctx + 0x610) += *(s32 *)(gs_ctx + 0x608);
        gs_ctx = GP32(-0x7B50);
        *(s32 *)(gs_ctx + 0x574) = *(s32 *)(gs_ctx + 0x570) + *(s32 *)(gs_ctx + 0x614) * 160000 + *(s32 *)(gs_ctx + 0x610) * 16;
        *(s32 *)(GP32(-0x7B50) + 0x608) = 0;
    }

    if (GP8(0xAF4) == 0xD) {
        prim_set_viewport(0, 0, 0x200, 0x1C0);
        text_set_clip_rect(0, 0, 0x200, 0x1C0);
        hud_pause_poll_input();
    } else if ((s8)GP8(0xA55) >= 0) {
        prim_set_viewport(0, 0, 0x200, 0x1C0);
        text_set_clip_rect(0, 0, 0x200, 0x1C0);
        hud_pause_update_options();
    }

    if (GP8(0xAC2) != 0) {
        hud_draw_race_status_overlay();
    }
    if ((s8)GP8(0xA55) < 0) {
        actor_sweep_destroyed();
    }
}
