/* @orig func_001D29F0 0x001D29F0 */
#include "ps2types.h"

typedef struct HudPowerupEntryB {
    u8  powerup_id;
    u8  flag;
    u8  _pad_02[2];
    u32 sprite;
    u32 _unk_08;
} HudPowerupEntryB;

typedef struct HudPowerupTrayB {
    u8               _pad_00[0xbc0];
    HudPowerupEntryB entries[10];
    u8               _pad_c38[8];
    s32              count; /* 0xC40 */
} HudPowerupTrayB;

/* Appends a powerup icon entry to tray B (+0xBC0) and returns its slot index. */
s32 hud_powerup_b_append(HudPowerupTrayB *player_hud, u32 sprite, u8 powerup_id) {
    s32 idx = player_hud->count++;
    HudPowerupEntryB *entry = &player_hud->entries[idx];
    entry->sprite = sprite;
    entry->powerup_id = powerup_id;
    entry->flag = 0;
    return idx;
}
