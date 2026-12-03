/* @orig func_001D3E70 0x001D3E70 */
#include "ps2types.h"

typedef struct HudTelemetrySlot {
    u8  _pad_00[0x1288];
    u32 val0;
    u32 val1;
    u32 val2;
    u8  byte0;
    u8  byte1;
    u8  byte2;
} HudTelemetrySlot;

extern HudTelemetrySlot *D_0000D7E0; /* g_hud_mgr ($gp-0x2820) */

/* Stores 3 telemetry words and 3 status bytes into player `player_idx`'s HUD slot (+0x1288). */
void hud_set_telemetry_block(s32 player_idx, u32 val0, u32 val1, u32 val2, u8 byte0, u8 byte1, u8 byte2) {
    s32 offset = (player_idx << 4) - player_idx;
    offset = (offset << 3) - offset;
    offset <<= 5;
    HudTelemetrySlot *slot = (HudTelemetrySlot *)((u8 *)D_0000D7E0 + offset);
    slot->val0 = val0;
    slot->val1 = val1;
    slot->val2 = val2;
    slot->byte0 = byte0;
    slot->byte1 = byte1;
    slot->byte2 = byte2;
}
