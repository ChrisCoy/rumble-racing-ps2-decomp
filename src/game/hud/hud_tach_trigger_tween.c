#include "ps2types.h"

extern void hud_sprite_enqueue_tween(void *pool, void *tween_desc); /* func_001D6600 */

/*
 * hud_tach_trigger_tween (@orig func_001D0C30)
 *
 * Enqueues tachometer/gear indicator tween `idx` (stride 0xB0 at tach+0xE0)
 * into the widget's sprite tween pool (+0xD8), ignoring idx == -1.
 */
void hud_tach_trigger_tween(u8 *tach, s32 index)
{
    s32 idx = (s8)index;
    if (idx != -1) {
        hud_sprite_enqueue_tween(*(void **)(tach + 0xD8), tach + idx * 0xB0 + 0xE0);
    }
}
