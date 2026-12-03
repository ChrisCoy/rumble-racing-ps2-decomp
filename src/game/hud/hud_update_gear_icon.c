/* @orig func_001D25A0 0x001D25A0 */
#include "ps2types.h"

typedef struct HudGearView {
    u8  _pad_00[0xb30];
    u8  gear_icon; /* 0xB30 */
    u8  _pad_b31[0x153];
    s32 gear;      /* 0xC84 (-1 = reverse/neutral -> icon 5) */
} HudGearView;

/* Updates the HUD gear icon index (+0xB30) from the current gear (+0xC84), mapping -1 to 5. */
void hud_update_gear_icon(HudGearView *player_hud) {
    s32 gear = player_hud->gear;
    if (gear == -1) {
        player_hud->gear_icon = 5;
        return;
    }
    player_hud->gear_icon = (u8)gear;
}
