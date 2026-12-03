/* @orig func_00165780 0x00165780 */
#include "ps2types.h"

extern void heap_shutdown_noop(void); /* func_00120C30 */
extern void pad_stop_all_vibration(void); /* func_00123370 */
extern void stream_speech_abort(void); /* func_001259C0 */
extern void stream_sys_shutdown(void); /* func_00125D70 */
extern void script_vm_shutdown(void); /* func_00126A30 */
extern void script_events_shutdown(void); /* func_001272D0 */
extern void spawner_sys_shutdown(void); /* func_00127540 */
extern void res_list_shutdown(void); /* func_00127C40 */
extern void math_rand_sys_shutdown(void); /* func_00128030 */
extern void gs_vram_shutdown_noop(void);  /* empty stub; original passes an (ignored) pointer in $a0 */
extern void text_manager_shutdown(void); /* func_0012B280 */
extern void gs_ot_shutdown(void); /* func_0012C120 */
extern void render_item_pool_shutdown_noop(void); /* func_0012D550 */
extern void render_free_buffers(void); /* func_0012DD60 */
extern void fx_subsystems_shutdown(void); /* func_00135A90 */
extern void fx_mesh_grid_sys_shutdown(void); /* func_001461B0 */
extern void phys_pairs_shutdown(void); /* func_00153290 */
extern void cam_director_sys_shutdown(void); /* func_0015D560 */
extern void track_sys_shutdown(void); /* func_00160130 */
extern void timer_shutdown(void); /* func_00163DC0 */
extern void race_render_stub_shutdown(void); /* func_001641C0 */
extern void tex_table_shutdown(void); /* func_00164400 */
extern void render_obj_sys_shutdown(void); /* func_00168220 */
extern void gfx_scene_item_sys_shutdown(void); /* func_00169700 */
extern void scene_shutdown(void); /* func_0016B070 */
extern void actor_sys_shutdown(void); /* func_0016BCD0 */
extern void actor_inbox_sys_shutdown_noop(void); /* func_0016C9E0 */
extern void actor_grid_shutdown(void); /* func_0016D670 */
extern void prim_init(void); /* func_0016FC80 */
extern void prim_shutdown(void); /* func_0016FD20 */
extern void frontend_sys_shutdown(void); /* func_00183190 */
extern void ipu_img_shutdown(void); /* func_001A8390 */
extern void audio_set_pause(s32 a0); /* func_001ABF60 */
extern void audio_unmute_restore_volumes(void); /* func_001AC480 */
extern void audio_reset_race_state(void); /* func_001AC670 */
extern void prop_pool_shutdown(void); /* func_001ADD10 */
extern void dyn_shadow_sys_shutdown(void); /* func_001B5EF0 */
extern void particle_sys_shutdown(void); /* func_001B6BD0 */
extern void mpeg_sys_shutdown(void); /* func_001B8520 */
extern void env_rt_shutdown(void); /* func_001BD1B0 */
extern void fx_ribbon_sys_shutdown(void); /* func_001BE430 */
extern void gfx_screen_fx_shutdown(void); /* func_001BF1D0 */
extern void spr_vif_shutdown(void); /* func_001C0790 */
extern void minimap_sys_shutdown(void); /* func_001CA060 */
extern void fx_weather_sys_shutdown(void); /* func_001CB100 */
extern void gfx_plate_tex_shutdown(void); /* func_001CC020 */
extern void team_marker_shutdown(void); /* func_001CD0D0 */
extern void shadow_sys_shutdown(void); /* func_001CEEA0 */
extern void fx_env_sys_shutdown(void); /* func_001CF0B0 */
extern void decal_sys_shutdown(void); /* func_001CFEA0 */
extern void hud_sys_shutdown(void); /* func_001D3D10 */

extern u8 g_gs_vram_texture_allocs[]; /* D_001FD0B0 */

/* Shuts down and resets game subsystems depending on mode flag. */
void game_mode_shutdown(s32 a0) {
    s32 i;
    u8 *ptr;

    if (a0 != 0) {
        frontend_sys_shutdown();
        phys_pairs_shutdown();
        audio_set_pause(0);
        audio_reset_race_state();
        stream_sys_shutdown();
        script_vm_shutdown();
        actor_inbox_sys_shutdown_noop();
        actor_sys_shutdown();
        res_list_shutdown();
        math_rand_sys_shutdown();
        decal_sys_shutdown();
        fx_env_sys_shutdown();
        team_marker_shutdown();
        render_item_pool_shutdown_noop();
        gfx_plate_tex_shutdown();
        fx_weather_sys_shutdown();
        spr_vif_shutdown();
        render_obj_sys_shutdown();
        shadow_sys_shutdown();
        gfx_scene_item_sys_shutdown();
        fx_mesh_grid_sys_shutdown();
        fx_subsystems_shutdown();
        env_rt_shutdown();
        gfx_screen_fx_shutdown();
        fx_ribbon_sys_shutdown();
        particle_sys_shutdown();
        track_sys_shutdown();
        ipu_img_shutdown();
        scene_shutdown();
        dyn_shadow_sys_shutdown();
        prim_shutdown();
        tex_table_shutdown();
        timer_shutdown();
        render_free_buffers();
        gs_ot_shutdown();
        mpeg_sys_shutdown();
        text_manager_shutdown();
        gs_vram_shutdown_noop();
        ptr = g_gs_vram_texture_allocs;
        i = 0;
        do {
            gs_vram_shutdown_noop();
            i++;
            ptr += 0x414;
        } while (i < 2);
        race_render_stub_shutdown();
        heap_shutdown_noop();
    } else {
        u8 state;
        hud_sys_shutdown();
        pad_stop_all_vibration();
        state = GP8(0xaf4);
        if (state == 11 || state == 12) {
            *(u32 *)(GP32(0xad0) + 0x30) = 0;
        } else if (state == 5) {
            *(u32 *)(GP32(0xad0) + 0x30) = 3;
        } else if (state == 14) {
            *(u32 *)(GP32(0xad0) + 0x30) = 2;
        } else if (state == 6) {
            *(u32 *)(GP32(0xad0) + 0x30) = 2;
        } else {
            *(u32 *)(GP32(0xad0) + 0x30) = 4;
        }
        env_rt_shutdown();
        decal_sys_shutdown();
        fx_env_sys_shutdown();
        team_marker_shutdown();
        render_item_pool_shutdown_noop();
        gfx_plate_tex_shutdown();
        fx_weather_sys_shutdown();
        minimap_sys_shutdown();
        spr_vif_shutdown();
        fx_mesh_grid_sys_shutdown();
        gfx_screen_fx_shutdown();
        fx_ribbon_sys_shutdown();
        cam_director_sys_shutdown();
        particle_sys_shutdown();
        audio_set_pause(0);
        audio_unmute_restore_volumes();
        actor_inbox_sys_shutdown_noop();
        actor_sys_shutdown();
        stream_speech_abort();
        audio_reset_race_state();
        stream_sys_shutdown();
        script_vm_shutdown();
        spawner_sys_shutdown();
        prop_pool_shutdown();
        script_events_shutdown();
        actor_grid_shutdown();
        render_obj_sys_shutdown();
        shadow_sys_shutdown();
        gfx_scene_item_sys_shutdown();
        res_list_shutdown();
        math_rand_sys_shutdown();
        phys_pairs_shutdown();
        track_sys_shutdown();
        scene_shutdown();
        dyn_shadow_sys_shutdown();
        prim_init();
        tex_table_shutdown();
        timer_shutdown();
        render_free_buffers();
        gs_ot_shutdown();
        text_manager_shutdown();
        gs_vram_shutdown_noop();
        ptr = g_gs_vram_texture_allocs;
        i = 0;
        do {
            gs_vram_shutdown_noop();
            i++;
            ptr += 0x414;
        } while (i < 2);
        race_render_stub_shutdown();
        fx_subsystems_shutdown();
        heap_shutdown_noop();
    }
}
