#include "ps2types.h"
#include "game/hud.h"

/* Reserves the next 0xE0-byte slot in a 20-slot HUD tween ring buffer. */
void *hud_tween_ring_push(HudTweenRing *ring)
{
    s32 index = ring->write_idx;
    void *slot = ring->slots + index * HUD_TWEEN_SLOT_SIZE;

    if (index != HUD_TWEEN_RING_CAPACITY - 1) {
        ring->write_idx = index + 1;
    } else {
        ring->write_idx = 0;
    }

    ring->count += 1;
    return slot;
}
