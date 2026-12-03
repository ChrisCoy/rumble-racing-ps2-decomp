#include "ps2types.h"
#include "game/hud.h"

/* Resets a HUD tween ring buffer to empty. */
void hud_tween_ring_reset(HudTweenRing *ring)
{
    ring->read_idx = 0;
    ring->write_idx = 0;
    ring->count = 0;
}
