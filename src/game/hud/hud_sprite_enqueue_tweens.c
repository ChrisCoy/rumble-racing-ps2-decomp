#include "ps2types.h"
#include "game/hud.h"

extern void hud_sprite_enqueue_tween(u32 sprite, void *tween_src); /* func_001D6600 */

/*
 * Enqueues `count` consecutive 0xB0-byte tween descriptors onto a HUD sprite.
 */
void hud_sprite_enqueue_tweens(u32 sprite, u8 *src, s32 count)
{
    while (count > 0) {
        hud_sprite_enqueue_tween(sprite, src);
        count--;
        src += HUD_TWEEN_SRC_SIZE;
    }
}
