#include "ps2types.h"

extern void cam_zone_link_all(void); /* func_0015D6B0 */
extern u32 D_000004A4; /* player 1 finish-cam active flag */
extern u32 D_000004A0; /* player 0 finish-cam active flag */

/* Resets the race camera director and clears both players' finish-cam flags. */
void cam_director_reset(void)
{
    cam_zone_link_all();
    D_000004A4 = 0;
    D_000004A0 = 0;
}
