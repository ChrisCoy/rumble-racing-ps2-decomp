/* @orig func_0016C220 0x0016C220 */
#include "ps2types.h"
#include "game/actor.h"

extern void *actor_pool_alloc(void *size); /* func_0016BB60 */
extern void actor_list_append(Actor *actor); /* func_0016C120 */
extern s32 D_001F25F0; /* monotonic actor ID counter */

typedef void *(*ActorSizeFn)(s32, ...);
typedef void (*ActorInitFn)(s32, void *, void *, s32);

/**
 * actor_create_flagged - create and register an Actor and set bit 30 (0x40000000) in actor->flags.
 *
 * Caller: func_00127770.
 * @orig func_0016C220
 */
void *actor_create_flagged(void **init_args) {
    ActorSizeFn size_fn = (ActorSizeFn)*init_args;
    Actor *actor = (Actor *)actor_pool_alloc(size_fn(1, 0, 0, 0));

    actor->class_fn = (ActorClassFn)*init_args;
    D_001F25F0++;
    actor->id = D_001F25F0;

    ((ActorInitFn)actor->class_fn)(2, actor, init_args, 0);
    actor_list_append(actor);

    actor->flags |= 0x40000000;
    return actor;
}
