#include "ps2types.h"

extern void frontend_showroom_reset_anim(s32 slot_idx); /* func_001C67A0 */
extern void audio_clear_engine_flag_a(void);            /* func_001AB7B0 */
extern u8 *D_001F28FC;                                  /* frontend state manager */

/*
 * frontend_showroom_reset_car (@orig func_001C6750)
 *
 * Writes `slot_idx` into the showroom preview car's player-info byte, resets
 * its idle/rev animation timer, and clears audio engine flag A.
 */
void frontend_showroom_reset_car(s32 slot_idx)
{
    u8 *player_info = *(u8 **)(*(u8 **)(*(u8 **)(D_001F28FC + slot_idx * 4 + 0x780) + 0xa08) + 0x158);
    *player_info = (u8)slot_idx;
    frontend_showroom_reset_anim(slot_idx);
    audio_clear_engine_flag_a();
}
