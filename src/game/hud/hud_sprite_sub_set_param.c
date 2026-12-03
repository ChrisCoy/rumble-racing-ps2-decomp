#include "ps2types.h"
#include "game/hud.h"

/* Sets both parameter words (+0x608 and +0x638) on a HUD sprite sub-object. */
void hud_sprite_sub_set_param(HudSpriteSub *sub, u32 value)
{
    sub->param_b = value;
    sub->param_a = value;
}
