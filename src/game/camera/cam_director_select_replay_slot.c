#include "ps2types.h"

/* The original reaches its callee with a frameless tail jump (`j`); the build disables sibling calls
   globally, so enable them here: callees then run at the original stack depth. */
#pragma GCC optimize ("optimize-sibling-calls")

extern u32 D_001F1BC8[]; /* per-player replay-cam flag ($gp+0x4D8) */
extern void cam_director_select_slot(s32 player, s32 slot); /* func_0015C9A0 */

/* Enables replay camera mode for `player` and selects `slot`. */
void cam_director_select_replay_slot(s32 player, s32 slot)
{
    D_001F1BC8[player] = 1;
    cam_director_select_slot(player, slot);
}
