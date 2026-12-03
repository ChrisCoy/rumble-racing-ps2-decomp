/* @orig func_0016C1F0 0x0016C1F0 */
#include "ps2types.h"
#include "game/actor.h"

extern Actor *actor_create(void *init_args); /* func_0016C150 */

/**
 * actor_create_id - create an Actor via actor_create and return its unique ID, or -2 on failure.
 *
 * Caller: RR_HandleCact.
 * @orig func_0016C1F0
 */
s32 actor_create_id(void *init_args)
{
    Actor *actor = actor_create(init_args);
    if (actor == NULL) {
        return -2;
    }
    return actor->id;
}
