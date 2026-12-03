/* @orig func_0016CDC0 0x0016CDC0 */
#include "ps2types.h"
#include "game/actor.h"

extern void actor_destroy(Actor *actor); /* func_0016C5F0 */

/**
 * actor_mark_dead - set dead flag (0x04000000) on actor->flags and optionally call actor_destroy.
 *
 * Returns 1 if newly marked dead, 0 if already marked. Caller: actor_base_dispatch.
 * @orig func_0016CDC0
 */
s32 actor_mark_dead(Actor *actor, s32 run_destroy) {
    u32 flags = actor->flags;
    if ((flags & 0x04000000) != 0) {
        return 0;
    }
    actor->flags = flags | 0x04000000;
    if (run_destroy != 0) {
        actor_destroy(actor);
    }
    return 1;
}
