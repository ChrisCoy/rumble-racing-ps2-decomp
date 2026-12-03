/* @orig func_00166110 0x00166110 */
#include "ps2types.h"

extern void util_mem_copy(u32 a0, u32 a1, s32 a2); /* func_00120330 */
extern void stream_speech_poll_start(u32 *out_val); /* func_00125150 */
extern void stream_voice_update(void); /* func_00125620 */
extern void script_timers_tick(s32 amount); /* func_00126A40 */
extern void script_events_update(s32 a0); /* func_00127440 */
extern void spawner_update_all(s32 a0); /* func_001279B0 */
extern void fx_subsystems_update(f32 f12); /* func_001358F0 */
extern void phys_pairs_solve_all(f32 f12); /* func_00153150 */
extern void cam_director_update_all(f32 f12); /* func_0015D3E0 */
extern void track_update_env_phase(s32 a0); /* func_00160180 */
extern void race_update_mirror_cam(s32 a0, s32 a1); /* func_00164910 */
extern void scene_select_view(s32 a0); /* func_0016B0F0 */
extern void scene_clear_draw_lists(void); /* func_0016B120 */
extern void scene_update_actor_sounds(s32 a0); /* func_0016B160 */
extern void scene_set_camera_and_lod(u32 a0); /* func_0016B790 */
extern void scene_cull_views(void); /* func_0016B950 */
extern s32 actor_list_head(void); /* func_0016BCC0 */
extern void actor_dispatch_all(s32 a0, s32 a1, s32 a2); /* func_0016BD60 */
extern void actor_dispatch_damaged(void); /* func_0016BDE0 */
extern void actor_process_inboxes(void); /* func_0016BE90 */
extern void actor_grid_collide_all(void); /* func_0016D710 */
extern void race_update_cars(s32 a0); /* func_0017AE50 */
extern void audio_update(void); /* func_001AB5F0 */
extern void audio_update_listeners(void); /* func_001AD500 */
extern void track_anim_props_update(void); /* func_001AE820 */
extern void team_marker_update(s32 delta); /* func_001CD160 */
extern void fx_env_advance_timers(s32 delta); /* func_001CF0C0 */

extern u8 D_00228880;

/* Updates per-frame game simulation, vehicle physics, and player states. */
void race_sim_update_frame(void) {
    u8 *p_acc = (u8 *)(ps2_gp + 0xacc);
    u8 *p_ac8 = (u8 *)(ps2_gp + 0xac8);
    s32 i = 0;
    s32 mode;
    f32 dt;

    do {
        i++;
        *p_acc++ = 0;
        *p_ac8++ = 0;
    } while (i < 2);

    mode = GP32(0x9c8);
    GP8(0xc98) = 0;
    if (mode == 1 && D_00228880 == 1) {
        GP8(0xc98) = 1;
    }

    if (mode == 1) {
        u32 p = GP32(0xbb0);
        if (p == 0 ||
            (*(u32 *)(*(u32 *)(p + 0x158) + 0xc) & GP32(0x1134)) == 0 ||
            *(s32 *)(GP32(0xad0) + 0x2c) != 0 ||
            *(s32 *)(p + 0x10c) != 0 ||
            *(s8 *)(ps2_gp + 0xa55) >= 0) {
            GP8(0xc98) = 1;
        }
    }

    dt = (f32)(s32)GP32(0xbc4) / 1200.0f;
    if (GP32(0x9e0) == 0 && *(s8 *)(ps2_gp + 0xa55) < 0) {
        s32 delta;
        u32 base;

        GP32(0x9d4) = GP32(0x9d4) + 1;
        script_timers_tick((s32)GP32(0xbc4));
        actor_process_inboxes();
        phys_pairs_solve_all(dt);
        team_marker_update(GP32(0xbc4));
        fx_env_advance_timers(GP32(0xbc4));
        race_update_cars(GP32(0xbc4));
        actor_dispatch_all(6, GP32(0xbc4), 0);
        actor_dispatch_damaged();
        delta = GP32(0xbc4);
        *(s32 *)(GP32(-0x3d00) + 0x650) = delta;
        base = GP32(-0x3d00);
        *(s32 *)(base + 0x654) += delta;
        fx_subsystems_update(dt);
        track_anim_props_update();
        track_update_env_phase(GP32(0xbc4));
        stream_speech_poll_start(NULL);
        stream_voice_update();
    }

    if (GP32(0x9e0) == 0 && *(s8 *)(ps2_gp + 0xa55) < 0) {
        cam_director_update_all(dt);
    }

    if (GP32(0x9c8) == 1 && D_00228880 == 0) {
        scene_select_view(1);
        *(u32 *)(*(u32 *)(GP32(-0x6648) + 4) + 0x1198) = 0x44610000;
        scene_set_camera_and_lod(GP32(0x4ac));
        race_update_mirror_cam(0, 1);
        GP8(0xacd) = 1;
    } else {
        u8 *s0 = (u8 *)(ps2_gp + 0x1110);
        u32 *s1 = (u32 *)(ps2_gp + 0xbb0);
        u32 *s2 = (u32 *)(ps2_gp + 0x4a8);
        u32 *s3 = (u32 *)(ps2_gp + 0x9c0);
        u8 *s4 = (u8 *)(ps2_gp + 0xac8);
        s32 idx;

        for (idx = 0; idx < (s32)GP32(0xae0); idx++) {
            u32 p;
            scene_select_view(idx);
            p = *s1;
            if ((*(u32 *)(*(u32 *)(p + 0x158) + 0xc) & *(u32 *)(s0 + 0x24)) != 0 &&
                *(s32 *)(GP32(0xad0) + 0x2c) == 0 &&
                *(s32 *)(p + 0x10c) == 0 &&
                *(s8 *)(ps2_gp + 0xa55) < 0) {
                util_mem_copy(*s3, *s2, 0x660);
                scene_set_camera_and_lod(*s3);
                race_update_mirror_cam(idx, idx);
                *s4 = 1;
            } else {
                scene_set_camera_and_lod(*s2);
            }
            s0 += 0x34;
            s1++;
            s2++;
            s3++;
            s4++;
        }
    }

    scene_clear_draw_lists();
    scene_cull_views();
    scene_update_actor_sounds(actor_list_head());
    if (GP32(0x9e0) == 0 && *(s8 *)(ps2_gp + 0xa55) < 0) {
        actor_grid_collide_all();
        spawner_update_all(GP32(0xbc4));
        script_events_update(GP32(0xbc4));
    }
    audio_update_listeners();
    audio_update();
}
