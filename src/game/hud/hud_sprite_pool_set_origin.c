#include "ps2types.h"
#include "game/hud.h"

/* Sets the base origin/scale vector on a HUD sprite pool. */
void hud_sprite_pool_set_origin(HudPool *pool, f32 x, f32 y, f32 z)
{
    pool->origin_x = x;
    pool->origin_y = y;
    pool->scale_z = z;
}
