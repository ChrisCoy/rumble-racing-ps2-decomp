#include "ps2types.h"

extern u32 hud_sprite_get_sub(u32 sprite);              /* func_001D6770 */
extern void hud_sprite_sub_stop_blink(volatile u8 *sub); /* func_001D7620 */

typedef struct HudWidget {
    u32 pad_00;
    u32 sprite; /* +0x04 */
} HudWidget;

/* Stops/hides the blink animation on a HUD widget's sprite sub-object. */
void hud_widget_stop_blink(HudWidget *widget)
{
    u32 sub = hud_sprite_get_sub(widget->sprite);
    hud_sprite_sub_stop_blink((volatile u8 *)sub);
}
