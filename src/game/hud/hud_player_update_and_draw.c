/* @orig func_001D3D60 0x001D3D60 */
#include "ps2types.h"

/*
 * Callee prototypes
 */
extern void hud_update_player_telemetry(f32 dt, void *ptr);
extern void hud_begin_player_pass(void);
extern void hud_update_score_popup(f32 dt, void *ptr);
extern void hud_tach_check_mode_change(void *ptr);
extern void hud_draw_minimap(void *ptr);
extern void hud_draw_tachometer_group(void *ptr, f32 dt);
extern void hud_anim_mgr_update(void *ptr, f32 dt);
extern void hud_powerup_a_poll_blinks(void *ptr);
extern void hud_powerup_b_poll_noop(void);
extern void hud_draw_timers(f32 delta_time, void *obj_ptr);
extern void hud_draw_lap_counter(void *ptr);
extern void hud_draw_race_pos(void *ptr);
extern void hud_draw_score(void *ptr);
extern void hud_draw_player_name(void *ptr);

/*
 * Globals
 */
extern u8 *g_hud_mgr; /* gp-relative pointer at -0x2820($gp) -> 0x00282820 */
extern s8 D_001F2145;  /* gp-relative flag at 0x0a55($gp) */

/*
 * func_001D3D60
 *
 * Updates entity simulation / physics state for a given entity index and time step.
 * Computes delta time in seconds (param_2 * (1.0f / 1200.0f)) and passes sub-object
 * pointers to several subsystem update routines.
 */
void hud_player_update_and_draw(s32 index, s32 steps)
{
    f32 dt;
    f32 sim_dt;
    u8 *base;
    u8 *entity;

    /* dt = steps * (1.0f / 1200.0f) = steps * 0.00083333335f (0x3a5a740e) */
    dt = (f32)steps * 0.00083333335f;

    /* index * 0xd20: (index * 15 * 7) << 5 = index * 105 * 32 = index * 3360 (0xd20) */
    base = g_hud_mgr + index * 0xd20;
    entity = base + 0x640;

    hud_update_player_telemetry( dt, entity);
    hud_begin_player_pass();
    hud_update_score_popup( dt, entity);
    hud_tach_check_mode_change(entity);
    hud_draw_minimap(entity);
    hud_draw_tachometer_group(entity, dt);

    if (D_001F2145 >= 0) {
        sim_dt = 0.0f;
    } else {
        sim_dt = dt;
    }

    hud_anim_mgr_update(entity + 0xbf0, sim_dt);
    hud_powerup_a_poll_blinks(entity);
    hud_powerup_b_poll_noop(); /* empty stub: $a0/$f12 (entity, dt) flow through to the next call */
    hud_draw_timers(dt, entity);
    hud_draw_lap_counter(entity);
    hud_draw_race_pos(entity);
    hud_draw_score(entity);
    hud_draw_player_name(entity);
}
