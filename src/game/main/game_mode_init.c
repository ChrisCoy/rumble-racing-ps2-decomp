/* @orig func_00165260 0x00165260 */
#include "ps2types.h"

extern void heap_reset_ranges(void);
extern s32 gs_get_vram_layout(s32 *out_a, s32 *out_b);
extern void pad_set_vibration_enabled(s32 a0, s32 a1);
extern void stream_sys_init(s32 a0, s32 a1);
extern void script_vm_init(void);
extern void script_events_init(void);
extern void spawner_sys_init(void);
extern void res_list_init(void);
extern void math_rand_sys_init(u32 a0);
extern void gs_vram_init(void *a0, s32 a1, s32 a2);
extern void text_manager_init(void);
extern void gs_ot_init(void);
extern void render_item_pool_sys_init(void);
extern void render_init(void);
extern void fx_subsystems_init(void);
extern void fx_mesh_grid_sys_init(void);
extern void phys_pairs_init(void);
extern void cam_director_sys_init(void);
extern void track_sys_init(void);
extern void timer_init(void);
extern void timer_start(s32 a0);
extern u64 timer_elapsed(s32 a0);
extern void race_render_stub_init(void);
extern void tex_table_init(s32 a0);
extern void race_voice_queue_init(void);
extern void render_obj_sys_init(void);
extern void gfx_scene_item_sys_init(void);
extern void scene_init(s32 a0, s32 a1, s32 a2);
extern void actor_sys_init(void);
extern void actor_inbox_sys_init_noop(void);
extern void actor_grid_init(void);
extern void prim_init(void);
extern void race_clear_globals(void);
extern void race_start_marker_sys_init(void);
extern void ai_cnet_sys_init(void);
extern void vu0_sys_init(void);
extern void frontend_clear_globals(void);
extern void frontend_sys_init(void);
extern void frontend_show_loadscreen(void);
extern void frontend_play_intro_movies(void);
extern void ipu_img_init(void);
extern void audio_race_init(s32 a0);
extern void prop_pool_init(void);
extern void dyn_shadow_sys_init(s32 a0);
extern void particle_sys_init(void);
extern void vu1_init_all(void);
extern void env_rt_sys_init(s32 a0);
extern void perf_frame_init(void);
extern void fx_ribbon_sys_init(void);
extern void gfx_screen_fx_init(void);
extern void spr_vif_init(void);
extern u32 replay_init_buffers(u32 a0);
extern void minimap_sys_init(void);
extern void fx_weather_sys_init(void);
extern void gfx_plate_tex_init(void);
extern void team_marker_init(void);
extern void shadow_sys_init(void);
extern void fx_env_sys_init(void);
extern void decal_sys_init(void);
extern void hud_sys_init(void);

extern u8 g_gs_vram_texture_allocs[];
extern u8 D_0022A046;
extern u8 D_0022A047;

/* Initializes frontend or race mode heaps, managers, and state variables. */
void game_mode_init(s32 a0, s32 a1) {
    s32 sp30, sp34, sp38, sp3c;
    s32 i;
    s32 r;

    GP32(0x9e0) = 0;
    GP8(0x9e4) = 0;
    GP8(0x9e5) = 0;
    GP32(0x9d8) = 0;
    GP32(0x9d4) = 0;
    GP32(0x9dc) = 1;

    if (a1 != 0) {
        heap_reset_ranges();
        race_render_stub_init();
        r = gs_get_vram_layout(&sp34, &sp30);
        gs_vram_init((void *)(ps2_gp - 0x1490), 0x4000, r);
        for (i = 0; i < 2; i++) {
            gs_vram_init(g_gs_vram_texture_allocs + i * 0x414, sp30 + 1, sp34);
        }
        text_manager_init();
        vu0_sys_init();
        vu1_init_all();
        gs_ot_init();
        render_init();
        tex_table_init(14);
        prim_init();
        timer_init();
        ipu_img_init();
        math_rand_sys_init(ps2_mfc0_count()); /* orig 0x00165354: mfc0 $a0, $Count */
        dyn_shadow_sys_init(0);
        scene_init(2, 2, 0);
        gfx_scene_item_sys_init();
        shadow_sys_init();
        render_obj_sys_init();
        track_sys_init();
        particle_sys_init();
        env_rt_sys_init(2);
        fx_ribbon_sys_init();
        gfx_screen_fx_init();
        phys_pairs_init();
        fx_subsystems_init();
        res_list_init();
        audio_race_init(1);
        actor_sys_init();
        actor_inbox_sys_init_noop();
        script_vm_init();
        stream_sys_init(a0, 0x40);
        race_voice_queue_init();
        fx_mesh_grid_sys_init();
        spr_vif_init();
        fx_weather_sys_init();
        gfx_plate_tex_init();
        render_item_pool_sys_init();
        team_marker_init();
        fx_env_sys_init();
        decal_sys_init();
        frontend_sys_init();
        timer_start(0);
        timer_start(1);
        if (GP8(-0x667c) != 0) {
            frontend_play_intro_movies();
        }
        *(u64 *)(ps2_gp + 0x9b8) = timer_elapsed(0);
        *(u64 *)(ps2_gp + 0x9b0) = timer_elapsed(1);
    } else {
        u32 p_ad0;
        heap_reset_ranges();
        race_render_stub_init();
        r = gs_get_vram_layout(&sp3c, &sp38);
        gs_vram_init((void *)(ps2_gp - 0x1490), 0x4000, r);
        for (i = 0; i < 2; i++) {
            gs_vram_init(g_gs_vram_texture_allocs + i * 0x414, sp38 + 1, sp3c);
        }
        text_manager_init();
        vu0_sys_init();
        vu1_init_all();
        gs_ot_init();
        render_init();
        timer_init();
        tex_table_init(14);
        prim_init();
        dyn_shadow_sys_init(0);
        scene_init(2, 2, 0);
        track_sys_init();
        race_voice_queue_init();
        math_rand_sys_init(replay_init_buffers(ps2_mfc0_count())); /* orig 0x0016556C: mfc0 $a0, $Count */
        res_list_init();
        audio_race_init(0);
        actor_sys_init();
        actor_inbox_sys_init_noop();
        gfx_scene_item_sys_init();
        shadow_sys_init();
        render_obj_sys_init();
        actor_grid_init();
        script_events_init();
        spawner_sys_init();
        prop_pool_init();
        script_vm_init();

        p_ad0 = GP32(0xad0);
        GP8(0xaf4) = 1;
        GP8(0xac4) = 0;
        GP8(0xac3) = 0;
        GP8(0xac2) = 0;
        GP8(0xac1) = 0;
        GP32(0xbb8) = 0;
        GP8(0xa41) = 0;
        GP8(0xa40) = 0;
        GP8(0xa55) = 0xff;
        GP32(0xaec) = 0xffffffff;
        GP8(0xa54) = 0xff;
        GP32(0xa44) = 0xffffffff;
        if (*(s32 *)(p_ad0 + 0x2c) != 0) {
            *(u32 *)(p_ad0 + 0x20) = GP32(0x9d0);
        } else {
            GP32(0x9d0) = *(u32 *)(p_ad0 + 0x20);
        }
        *(u32 *)(GP32(0xad0) + 0x30) = 4;

        phys_pairs_init();
        stream_sys_init(a0, 8);
        fx_subsystems_init();
        race_start_marker_sys_init();
        particle_sys_init();
        race_clear_globals();
        ai_cnet_sys_init();
        frontend_clear_globals();
        cam_director_sys_init();
        perf_frame_init();
        fx_ribbon_sys_init();
        gfx_screen_fx_init();
        fx_mesh_grid_sys_init();
        spr_vif_init();
        minimap_sys_init();
        fx_weather_sys_init();
        gfx_plate_tex_init();
        render_item_pool_sys_init();
        team_marker_init();
        fx_env_sys_init();
        decal_sys_init();
        env_rt_sys_init(2);
        hud_sys_init();
    }

    if (*(s32 *)(GP32(0xad0) + 0x2c) != 0 || GP8(0xace) != 0) {
        pad_set_vibration_enabled(0, 0);
        pad_set_vibration_enabled(1, 0);
    } else {
        pad_set_vibration_enabled(0, D_0022A046);
        pad_set_vibration_enabled(1, D_0022A047);
    }
    frontend_show_loadscreen();
    GP8(-0x667c) = 0;
}
