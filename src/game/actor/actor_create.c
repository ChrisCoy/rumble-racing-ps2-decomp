/* @orig func_0016C150 0x0016C150 */
#include "ps2types.h"
#include "game/actor.h"

extern void *actor_pool_alloc(void *size); /* actor pool allocator */
extern void actor_list_append(Actor *actor); /* func_0016C120 */
extern s32 D_001F25F0; /* monotonic actor ID counter */

/**
 * actor_create - allocate, initialize, and register an Actor from its class descriptor.
 *
 * Queries size via class_fn(1, 0, 0, 0), allocates via func_0016BB60, assigns ++D_001F25F0
 * to actor->id, runs class_fn(2, actor, init_args, 0), and appends to the global actor list.
 * 6 callers.
 * @orig func_0016C150
 */
Actor *actor_create(ActorClassFn *init_args)
{
    volatile u8 frame_pad[16]; /* GCC frame 0x20 -> 0x30 like the original (callees read stale stack) */
    ActorClassFn cb = *init_args;
    frame_pad[0] = 0;
    void *size = cb(1, (void *)0, (void *)0, (void *)0);
    Actor *actor = (Actor *)actor_pool_alloc(size);

    if (actor == (Actor *)0) {
        return (Actor *)0;
    }

    actor->class_fn = *init_args;
    D_001F25F0++;
    actor->id = D_001F25F0;

    actor->class_fn(2, actor, init_args, (void *)0);
    actor_list_append(actor);

    return actor;
}
