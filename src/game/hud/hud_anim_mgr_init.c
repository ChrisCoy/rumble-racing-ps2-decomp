#include "ps2types.h"
#include "game/hud.h"

extern void hud_text_pool_init(HudPool *pool);   /* func_001D5960 */
extern void hud_sprite_pool_init(HudPool *pool); /* func_001D6080 */

/* Resets the HUD animation manager timer and initializes both text and sprite pools. */
void hud_anim_mgr_init(HudAnimMgr *mgr)
{
    mgr->timer = 0.0f;
    hud_text_pool_init(&mgr->text_pool);
    hud_sprite_pool_init(&mgr->sprite_pool);
}
