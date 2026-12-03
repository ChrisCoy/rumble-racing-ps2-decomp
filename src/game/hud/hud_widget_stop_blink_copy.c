#include "ps2types.h"

extern u32 hud_sprite_get_sub(u32 sprite);  /* func_001D6770 */
extern void hud_sprite_sub_stop_blink(u32 sub); /* func_001D7620 */

/* Byte-for-byte duplicate of hud_widget_stop_blink (001D01B0). */
void hud_widget_stop_blink_copy(u8 *widget)
{
    hud_sprite_sub_stop_blink(hud_sprite_get_sub(*(u32 *)(widget + 4)));
}
