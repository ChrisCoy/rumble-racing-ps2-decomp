/* @orig func_001D2550 0x001D2550 */
#include "ps2types.h"

extern u32 hud_sprite_get_sub(u32 sprite);
extern void hud_sprite_sub_advance_gauge(u32 sub, f32 value);

typedef struct HudTrayBSlot {
    u32 sprite;
    u32 _unk_04;
    u32 _unk_08;
} HudTrayBSlot;

typedef struct HudTrayBView {
    u8           _pad_00[0xbc4];
    HudTrayBSlot slots[];
} HudTrayBView;

/* Updates the gauge/fill level of tray-B powerup slot `index` via func_001D7540. */
void hud_powerup_b_set_gauge(HudTrayBView *player_hud, s32 index, f32 progress)
{
    u32 sub = hud_sprite_get_sub(player_hud->slots[index].sprite);
    hud_sprite_sub_advance_gauge(sub, progress);
}
