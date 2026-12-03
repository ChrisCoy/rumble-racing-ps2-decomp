#include "ps2types.h"

extern void cam_director_select_replay_slot(s32 player, s32 slot); /* func_0015DB80 */
extern void cam_director_activate_zone(void *player, void *zone);  /* func_0015DD50 */

/*
 * Switches `player` to the post-race finish camera: activates the track's
 * finish-line camera zone ($gp+0x498) if present, else selects replay slot 3.
 */
void cam_director_trigger_finish(s32 player)
{
    void *finish_zone = (void *)GP32(0x498);

    if (finish_zone == 0) {
        cam_director_select_replay_slot(player, 3);
    } else {
        ((s32 *)(ps2_gp + 0x4D8))[player] = 1;
        cam_director_activate_zone((void *)player, finish_zone);
        ((s32 *)(ps2_gp + 0x4A0))[player] = 1;
    }
}
