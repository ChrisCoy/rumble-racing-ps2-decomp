/* @orig func_001D3D10 0x001D3D10 */
#include "ps2types.h"

extern u8 *g_hud_mgr;
extern void hud_player_shutdown(u8 *player_hud);

/* Shuts down both per-player HUD slots (stride 0xD20 starting at g_hud_mgr + 0x640). */
void hud_sys_shutdown(void)
{
    s32 i;
    for (i = 0; i < 2; i++) {
        hud_player_shutdown(g_hud_mgr + i * 0xd20 + 0x640);
    }
}
