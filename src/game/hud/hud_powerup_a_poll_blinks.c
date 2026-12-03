/* @orig func_001D3BC0 0x001D3BC0 */
#include "ps2types.h"

extern u32 hud_sprite_get_sub(u32 sprite);
extern void hud_sprite_sub_is_blinking(u32 sub);

typedef struct HudTrayAEntry {
    u8  powerup_id;
    u8  blink_mode;
    u16 _pad_02;
    u32 sprite;
} HudTrayAEntry;

/* Polls blink completion for every blinking entry in a player's powerup tray A (+0xBB0). */
void hud_powerup_a_poll_blinks(u8 *player_hud)
{
    s32 i = 0;
    HudTrayAEntry *entry = (HudTrayAEntry *)(player_hud + 0xbb0);
    while (i < *(s32 *)(player_hud + 0xc3c)) {
        if (entry->blink_mode != 0) {
            hud_sprite_sub_is_blinking(hud_sprite_get_sub(entry->sprite));
        }
        entry++;
        i++;
    }
}
