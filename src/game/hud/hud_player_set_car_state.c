/* @orig func_001D2800 0x001D2800 */
#include "ps2types.h"

typedef struct HudPlayerCarFields {
    u8  _pad_00[0xc58];
    u32 timer_a;   /* 0xC58 */
    u32 timer_b;   /* 0xC5C */
    u8  _pad_c60[0x30];
    u32 car_state; /* 0xC90 */
} HudPlayerCarFields;

/* Binds car_state to a player HUD slot and clears its two status timers. */
void hud_player_set_car_state(HudPlayerCarFields *player_hud, u32 car_state) {
    player_hud->car_state = car_state;
    player_hud->timer_b = 0;
    player_hud->timer_a = 0;
}
