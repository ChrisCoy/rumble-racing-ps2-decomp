#include "ps2types.h"
#include "game/hud.h"

/* Pops the oldest entry from a 20-slot HUD tween ring buffer. */
void hud_tween_ring_pop(HudTweenRing *ring)
{
    if (ring->read_idx == HUD_TWEEN_RING_CAPACITY - 1) {
        ring->read_idx = 0;
    } else {
        ring->read_idx++;
    }
    ring->count--;
}
