/* @orig func_001D27F0 0x001D27F0 */
#include "ps2types.h"

typedef struct HudPlayerFlagsView {
    u8 _pad_00[0xc44];
    u8 flag_c44;
    u8 flag_c45;
} HudPlayerFlagsView;

/* Clears the two player HUD status bytes at +0xC44 and +0xC45. */
void hud_player_reset_flags(HudPlayerFlagsView *player_hud) {
    player_hud->flag_c44 = 0;
    player_hud->flag_c45 = 0;
}
