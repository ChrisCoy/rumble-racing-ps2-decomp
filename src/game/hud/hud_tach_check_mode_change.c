/* @orig func_001D11E0 0x001D11E0 */
#include "ps2types.h"

extern void hud_tach_trigger_tween(void *hud, s32 tween_id);
extern u8 D_001EE2C0[];

/**
 * Detects a HUD tachometer mode transition (`hud[0xB30] != hud[0xB31]`),
 * triggers the 4 transition tweens from table `D_001EE2C0[prev][cur][0..3]`,
 * and updates `hud[0xB31] = hud[0xB30]`.
 *
 * @orig func_001D11E0
 */
void hud_tach_check_mode_change(u8 *hud)
{
    u8 cur_mode = hud[0xb30];
    u8 prev_mode = hud[0xb31];

    if (cur_mode != prev_mode) {
        const s8 *tweens = (const s8 *)&D_001EE2C0[(prev_mode << 5) + (cur_mode << 2)];
        s32 i;
        for (i = 0; i < 4; i++) {
            hud_tach_trigger_tween(hud, tweens[i]);
        }
    }
    hud[0xb31] = hud[0xb30];
}
