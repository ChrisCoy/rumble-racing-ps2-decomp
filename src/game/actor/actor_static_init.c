/* @orig func_00153F30 0x00153F30 */
#include "ps2types.h"

extern void actor_base_dispatch(s32 op, void *actor, void *spawn_desc, void *arg3);

/* Initializes a static actor via actor_base_dispatch(2) and copies its extra params (+0x24/+0x28). */
s32 actor_static_init(u8 *actor, u8 *spawn_desc, void *arg3)
{
    u8 *extra;

    actor_base_dispatch(2, actor, spawn_desc, arg3);
    extra = *(u8 **)(spawn_desc + 8);
    *(u32 *)(actor + 0xEC) = *(u32 *)(extra + 0x24);
    *(f32 *)(actor + 0x74) = *(f32 *)(extra + 0x28);
    *(u32 *)(actor + 0xF0) = 0;

    return 0;
}
