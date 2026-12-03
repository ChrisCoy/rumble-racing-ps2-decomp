#include "ps2types.h"
#include "game/hud.h"

extern void hud_text_pool_free(u32 *buffer_slot);   /* func_001D5A10 */
extern void hud_sprite_pool_free(u32 *buffer_slot); /* func_001D6170 */

/* Releases the backing buffers of both the HUD text pool and sprite pool. */
void hud_anim_mgr_free(HudAnimMgr *mgr)
{
    hud_text_pool_free((u32 *)&mgr->text_pool);
    hud_sprite_pool_free((u32 *)&mgr->sprite_pool);
}
