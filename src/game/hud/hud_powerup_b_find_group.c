/* @orig func_001D2970 0x001D2970 */
#include "ps2types.h"

extern u8 D_001E5060[]; /* 0x80-byte powerup descriptor table (group id at +0x09) */

/* Finds an entry in powerup tray B (+0xBC0, stride 0xC) sharing the same non-zero group byte as powerup_id. */
s32 hud_powerup_b_find_group(void *player_hud, u32 powerup_id)
{
    u8 *entry = (u8 *)player_hud + 0xBC0;
    s32 count = *(s32 *)((u8 *)player_hud + 0xC40);
    u8 target_group = D_001E5060[(u32)(u8)powerup_id * 0x80 + 9];
    s32 i = 0;

    for (i = 0; i < count; i++, entry += 0xC) {
        u8 entry_group = D_001E5060[(u32)*entry * 0x80 + 9];
        if (target_group != 0 && entry_group != 0 && target_group == entry_group) {
            return i;
        }
    }

    return -1;
}
