#include "ps2types.h"

typedef struct HudPosEntry {
    u32 val0;
    u32 val4;
    u8  pad8[0xD20 - 8];
} HudPosEntry;

typedef struct HudPosView {
    u8          pad0[0x12AC];
    HudPosEntry entries[1];
} HudPosView;

extern HudPosView *g_hud_mgr;

/* Stores two u32 telemetry fields (+0x12AC, +0x12B0) into player `player`'s HUD slot. */
void hud_set_race_pos_pair(s32 player, u32 val0, u32 val4)
{
    s32 scaled = (player << 4) - player;
    s32 offset = ((scaled << 3) - scaled) << 5; /* player * 0xD20 */
    HudPosView *state = (HudPosView *)((u8 *)g_hud_mgr + offset);
    state->entries[0].val0 = val0;
    state->entries[0].val4 = val4;
}
