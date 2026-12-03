/* @orig func_001D3F40 0x001D3F40 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern u8 hud_get_player_mode(u8 *ptr);

/*
 * Global variables / tables resolved at link time
 */
extern u8 *g_hud_mgr; /* -0x2820($gp) -> base pointer */
extern u32 D_001EDB40[]; /* -0x3bb0($gp) -> lookup table */

/*
 * func_001D3F40
 *
 * Updates status/flags based on an index and a lookup table.
 * Computes base pointer using index * 0xD20 (derived from:
 *   v1 = a0 * 15; v1 = v1 * 7 = 105 * a0; a0 = v1 * 32 = 3360 * a0 = 0xD20 * a0)
 * Stores param_2 at offset 0x1287, reads entry from lookup table,
 * sets various bit flags at offsets 0x12C9, 0x12CA, 0x12CC, 0x12CD.
 * If flag bit 0x400 is set and func_001D01A0 returns >= 3,
 * sets byte at (base + 0x640 + 0xC8B = base + 0x12CB) to 1, else 0.
 */
void hud_set_player_state_flags(s32 index, u32 val_in) {
    u8 val = (u8)val_in;
    /* 
     * Multiplication by 0xD20 (3360):
     * index * 15 = (index << 4) - index
     * * 7        = (x << 3) - x
     * * 32       = x << 5
     */
    s32 offset = (((index * 15) * 7) << 5);
    u8 *base = (u8 *)g_hud_mgr + offset;
    u32 flags;
    u8 *sub = base + 0x640;

    base[0x1287] = val;
    flags = D_001EDB40[base[0x1287]];

    base[0x12C9] = (flags & 0x01) ? 1 : 0;
    base[0x12CA] = (flags & 0x02) ? 1 : 0;
    base[0x12CC] = (flags & 0x80) ? 1 : 0;
    base[0x12CD] = (flags & 0x100) ? 1 : 0;

    if ((flags & 0x400) != 0) {
        if (hud_get_player_mode(sub) < 3) {
            sub[0xC8B] = 0;
        } else {
            sub[0xC8B] = 1;
        }
    } else {
        sub[0xC8B] = 0;
    }
}
