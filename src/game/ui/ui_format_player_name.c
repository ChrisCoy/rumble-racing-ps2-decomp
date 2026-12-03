/* @orig func_001A4990 0x001A4990 */
#include "ps2types.h"

extern void strcpy(void *dst, const void *src);
extern const void *ui_string_get(s32 id);

/*
 * Formats a player name into dst based on the 2-byte player slot descriptor src:
 * - idx == -1: encodes a 2-byte icon/placeholder token (0xDE, src[1] + 1).
 * - idx in [0, 1]: copies the player's saved 11-byte name from D_00228640 + 0xC4.
 * - otherwise: copies the fallback string ui_string_get(0xA2B).
 */
void ui_format_player_name(u8 *dst, const s8 *src)
{
    s8 player_idx = src[0];

    if (player_idx == -1) {
        dst[0] = 0xDE;
        dst[1] = src[1] + 1;
        dst[2] = 0;
    } else if (player_idx < 0 || player_idx > 1) {
        const void *fallback = ui_string_get(0xA2B);
        strcpy(dst, fallback);
    } else {
        const u8 *save_data = (const u8 *)0x00228640;
        strcpy(dst, &save_data[player_idx * 11 + 0xC4]);
    }
}
