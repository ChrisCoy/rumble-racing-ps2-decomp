/* @orig func_001D2A20 0x001D2A20 */
#include "ps2types.h"

typedef struct HudPowerupEntryA {
    u8  powerup_id;
    u8  flags;
    u8  _pad_02[2];
    u32 sprite;
} HudPowerupEntryA;

typedef struct HudPowerupTrayA {
    u8               _pad_00[0xbb0];
    HudPowerupEntryA entries[17];
    u8               _pad_c38[4];
    s32              count; /* 0xC3C */
} HudPowerupTrayA;

/* Appends a powerup icon entry to tray A (+0xBB0) and returns its slot index. */
s32 hud_powerup_a_append(HudPowerupTrayA *player_hud, u32 sprite, u8 powerup_id) {
    s32 idx = player_hud->count;
    player_hud->count = idx + 1;
    player_hud->entries[idx].sprite = sprite;
    player_hud->entries[idx].powerup_id = powerup_id;
    player_hud->entries[idx].flags = 0;
    return idx;
}
