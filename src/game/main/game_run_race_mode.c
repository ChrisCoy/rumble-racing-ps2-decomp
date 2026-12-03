/* @orig func_001670A0 0x001670A0 */
#include "ps2types.h"

struct Vec4 {
    f32 x, y, z, w;
};

extern void gs_wait_vsync(void);
extern void res_dispatch_chunks(void);
extern void gs_ot_select_layer(s32 a0);
extern void gs_ot_set_layer_offset(u32 a0);
extern void gs_ot_set_sort_type(s32 a0);
extern void RR_GsSyncPathZero(void);
extern void fx_snap_all_emitters(void);
extern void phys_world_noop(void);
extern u32 camera_create(s32 a0);
extern void camera_destroy(u32 a0);
extern void camera_set_rotation(f32 f12, f32 f13, f32 f14, u32 a0, s32 a1);
extern void camera_set_pos(u32 a0, struct Vec4 *a1, s32 a2);
extern void camera_set_viewport(u32 a0, s32 a1, f32 f12, f32 f13, f32 f14, f32 f15);
extern void cam_race_init_players(void);
extern void cam_director_init_players(void);
extern void cam_director_set_replay_mode(s32 a0, s32 a1);
extern void track_find_dominant_light(void);
extern s32 track_get_world(void);
extern void track_query_ground(u32 a0, struct Vec4 *a1, s32 a2);
extern u8 track_curve_get_point(s32 index, struct Vec4 *dest);
extern void timer_start(s32 a0);
extern u64 timer_elapsed(s32 a0);
extern u32 race_create_mirror_cam(void);
extern void race_wait_frame_budget(void);
extern void race_update_timing_and_pause(void);
extern void race_check_pause_and_finish(void);
extern void race_sim_update_frame(void);
extern void race_render_frame(void);
extern void race_select_frame_buffers(void);
extern void race_present_and_profile_frame(void);
extern void scene_select_view(s32 a0);
extern void scene_set_view_count(u32 value);
extern void scene_set_camera_and_lod(u32 a0);
extern void scene_set_world(s32 a0);
extern void race_spawn_starting_grid(void);
extern void audio_flush(void);
extern void perf_frame_begin(void);
extern void minimap_build_track_geometry(void);
extern void fx_weather_start(s32 a0);
extern void gfx_plate_free_font_buf(void);
extern void gfx_plate_build_all(void);
extern void gfx_screen_fade_loop(s32 a0, s32 a1);
extern void hud_sys_init_players(void);
extern void hud_set_player_mode_byte(s32 a0, s32 a1);

extern u8 D_00228722;
extern u8 D_00228880;
extern u8 D_00228888;

/* Sets up viewports, players, audio, and runs the active race/demo loop. */
void game_run_race_mode(void) {
    struct Vec4 pos __attribute__((aligned(16)));
    s32 i, off;
    u32 *p_view;
    u32 *p_car;

    if (GP8(0xacf) != 0) {
        GP32(0x9c8) = 2;
    } else {
        GP32(0x9c8) = 1;
    }

    gs_wait_vsync();

    off = 0;
    for (i = 0; i < *(s32 *)(GP32(-0x6648) + 0x2340); i++) {
        gs_ot_set_layer_offset(*(u32 *)(GP32(-0x6648) + off + 0xcd8));
        gs_ot_select_layer(0);
        gs_ot_set_sort_type(1);
        off += 0x119c;
    }

    off = 0;
    for (i = 0; i < *(s32 *)(GP32(-0x6648) + 0x2340); i++) {
        gs_ot_set_layer_offset(*(u32 *)(GP32(-0x6648) + off + 0xcd8));
        gs_ot_select_layer(1);
        gs_ot_set_sort_type(4);
        off += 0x119c;
    }

    timer_start(0);
    timer_start(1);
    *(u64 *)(ps2_gp + 0x9b8) = timer_elapsed(0);
    *(u64 *)(ps2_gp + 0x9b0) = timer_elapsed(1);
    track_find_dominant_light();
    fx_weather_start(GP8(0xacf) != 0);
    scene_set_world(track_get_world());
    race_spawn_starting_grid();
    fx_snap_all_emitters();
    minimap_build_track_geometry();
    gfx_plate_build_all();
    gfx_plate_free_font_buf();

    *(u32 *)(GP32(-0x3d00) + 0xc) = GP32(0x9c8);
    if (GP32(0x9c8) == 1 && D_00228880 == 1) {
        scene_set_view_count(1);
    }

    track_curve_get_point(0, &pos);
    pos.y += 0.2f;
    pos.z += 2.5f;

    p_view = (u32 *)(ps2_gp + 0x4a8);
    for (i = 0; i < (s32)GP32(0x9c8); i++) {
        s32 h;
        *p_view = camera_create(i);
        scene_select_view(i);
        camera_set_pos(*p_view, &pos, 0);
        h = 0x1c0 / (s32)GP32(0x9c8);
        camera_set_viewport( *p_view, 0, 0.0f, (f32)(h * i), 512.0f, (f32)h);
        camera_set_rotation(3.1415927f, 0.0f, 0.0f, *p_view, 1);
        track_query_ground(*p_view + 0x5bc, &pos, 0);
        scene_set_camera_and_lod(*p_view);
        p_view++;
    }

    if (GP32(0x9c8) == 1 && D_00228880 == 0) {
        GP32(0x4ac) = race_create_mirror_cam();
        scene_select_view(1);
        camera_set_pos(GP32(0x4ac), &pos, 0);
        scene_set_camera_and_lod(GP32(0x4ac));
    }

    p_car = (u32 *)(ps2_gp + 0x9c0);
    for (i = 0; i < (s32)GP32(0xae0); i++) {
        *p_car++ = race_create_mirror_cam();
    }

    cam_race_init_players();
    cam_director_init_players();

    if (*(s32 *)(GP32(0xad0) + 0x2c) != 0) {
        for (i = 0; i < (s32)GP32(0xae0); i++) {
            cam_director_set_replay_mode(i, 1);
        }
    } else if (D_00228722 != 0) {
        cam_director_set_replay_mode(0, 1);
    } else {
        for (i = 0; i < (s32)GP32(0xae0); i++) {
            cam_director_set_replay_mode(i, 0);
        }
    }

    phys_world_noop();

    if (GP8(0xacf) == 0) {
        hud_set_player_mode_byte(0, D_00228888 ? 3 : 0);
    } else {
        hud_set_player_mode_byte(0, (D_00228888 ? 3 : 0) + 1);
        hud_set_player_mode_byte(1, (D_00228888 ? 3 : 0) + 2);
    }

    hud_sys_init_players();
    race_wait_frame_budget();
    perf_frame_begin();

    while (GP8(0xaf4) == 4 || GP8(0xaf4) == 13) {
        res_dispatch_chunks();
        race_select_frame_buffers();
        race_update_timing_and_pause();
        race_sim_update_frame();
        race_render_frame();
        race_present_and_profile_frame();
        race_check_pause_and_finish();
    }

    audio_flush();
    RR_GsSyncPathZero();

    p_car = (u32 *)(ps2_gp + 0x9c0);
    for (i = 0; i < (s32)GP32(0xae0); i++) {
        camera_destroy(*p_car++);
    }

    gfx_screen_fade_loop(1, 0);
}
