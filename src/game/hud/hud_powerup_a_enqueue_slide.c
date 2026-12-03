/* @orig func_001D2A50 0x001D2A50 */
#include "ps2types.h"
/* Tail-call thunk: keep frameless jump to match original stack depth. */
#pragma GCC optimize ("optimize-sibling-calls")

extern void hud_sprite_enqueue_tweens(u32 sprite, void *tween_desc, s32 count);

/* Enqueues a 1-step slide tween from (x0, y0) to (x1, y1) for a tray-A powerup sprite. */
void hud_powerup_a_enqueue_slide(f32 x0, f32 y0, f32 x1, f32 y1, void *unused_hud, u32 sprite) {
    (void)unused_hud;
    GPF32(-0x32b0) = x0;
    GPF32(-0x32ac) = y0;
    GPF32(-0x32a8) = x1;
    GPF32(-0x32a4) = y1;
    hud_sprite_enqueue_tweens(sprite, &GP8(-0x3330), 1);
}
