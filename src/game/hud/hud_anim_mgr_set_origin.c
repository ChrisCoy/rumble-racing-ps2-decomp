#include "ps2types.h"
#include "game/hud.h"

extern void hud_text_pool_set_origin(s32 pool, f32 x, f32 y, f32 z);   /* func_001D5A40 */
extern void hud_sprite_pool_set_origin(s32 pool, f32 x, f32 y, f32 z); /* func_001D61A0 */

/* Sets the origin/scale vector (x, y, z) on both pools of a HUD animation manager. */
void hud_anim_mgr_set_origin(s32 mgr, f32 x, f32 y, f32 z)
{
    hud_text_pool_set_origin(mgr, x, y, z);
    hud_sprite_pool_set_origin(mgr + (s32)__builtin_offsetof(HudAnimMgr, sprite_pool), x, y, z);
}
