#include "ps2types.h"

extern s32 math_rand_next_a(void);                            /* func_00127ED0 */
extern void cam_rig_bind_target(void *player, void *zone); /* func_00158220 */
extern void cam_director_pick_random_slot(void *player, u32 mask); /* func_0015D970 */

/*
 * Activates camera trigger `zone` for `player`: picks a random replay slot
 * when bit 0 of zone+0x5C is clear (or with 1/3 probability if extra bits are set),
 * otherwise binds the zone's fixed trackside camera via func_00158220.
 */
void cam_director_activate_zone(void *player, void *zone)
{
    u32 flags = *(u32 *)((u8 *)zone + 0x5c);

    if ((flags & 1) == 0) {
        cam_director_pick_random_slot(player, *(u32 *)((u8 *)zone + 0x5c));
    } else if ((flags & ~1) != 0 && (u8)math_rand_next_a() < 0x55) {
        cam_director_pick_random_slot(player, *(u32 *)((u8 *)zone + 0x5c));
    } else {
        cam_rig_bind_target(player, zone);
    }
}
