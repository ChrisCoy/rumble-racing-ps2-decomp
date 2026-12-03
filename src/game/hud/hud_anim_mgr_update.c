#include "ps2types.h"
#include "game/hud.h"

extern void hud_anim_mgr_update_pulse_colors(HudAnimMgr *mgr); /* func_001D4440 */
extern void hud_sprite_pool_update(HudPool *pool, HudAnimMgr *mgr, f32 dt); /* func_001D5F50 */
extern void hud_text_pool_update(f32 dt, HudAnimMgr *mgr);                  /* func_001D5840 */

/* Advances the HUD animation manager by `dt` seconds and updates all active sprites and text. */
void hud_anim_mgr_update(HudAnimMgr *mgr, f32 dt)
{
    mgr->timer += dt;
    hud_anim_mgr_update_pulse_colors(mgr);
    hud_sprite_pool_update(&mgr->sprite_pool, mgr, dt);
    hud_text_pool_update(dt, mgr);
}
