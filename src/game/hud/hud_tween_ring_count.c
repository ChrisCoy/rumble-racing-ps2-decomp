#include "ps2types.h"
#include "game/hud.h"

/* Returns the number of queued tweens in a HUD sprite's tween ring. */
s32 hud_tween_ring_count(HudTweenRing *ring)
{
    return ring->count;
}
