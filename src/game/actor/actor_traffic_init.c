#include "ps2types.h"

extern void actor_base_dispatch(void *cmd, void *actor, void *cfg, s32 arg3); /* func_0016D0A0 */
extern void ai_path_init_segment(void *actor, void *cfg, void *pos);          /* func_0017DAE0 */

/*
 * actor_traffic_init (@orig func_0017E170)
 *
 * Initializes an AI traffic actor: runs base actor init, sets spawn height
 * (+0x44) adjusted by render bounds (+0x80), initializes its AI path segment,
 * clears tumble state (+0x1B0), and sets active flag 0x20.
 */
void actor_traffic_init(void *cmd, u8 *actor, u8 *cfg, s32 arg3)
{
    u8 *ref;
    u8 *bounds;

    actor_base_dispatch(cmd, actor, cfg, arg3);

    ref = *(u8 **)(cfg + 8);
    *(f32 *)(actor + 0x44) = *(f32 *)(ref + 0x0c);

    bounds = *(u8 **)(actor + 0x80);
    if (bounds != NULL) {
        *(f32 *)(actor + 0x44) += (*(f32 *)(bounds + 0x44) - *(f32 *)(bounds + 0x34));
    }

    ai_path_init_segment(actor, cfg, actor + 0x40);

    *(u8 *)(actor + 0x1b0) = 0;
    *(u32 *)(actor + 0x88) |= 0x20;
    *(u32 *)(actor + 0x1b8) = *(u32 *)(actor + 0xb4);
}
