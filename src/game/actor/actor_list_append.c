/* @orig func_0016C120 0x0016C120 */
#include "ps2types.h"
#include "game/actor.h"

extern Actor *D_001F25F4; /* actor list tail */
extern Actor *D_001F25F8; /* actor list head */

/**
 * actor_list_append - append an Actor to the tail of the global singly-linked actor list.
 *
 * 2 callers (actor_create, actor_create_flagged).
 * @orig func_0016C120
 */
void actor_list_append(Actor *actor) {
    Actor *tail = D_001F25F4;
    if (tail != 0) {
        tail->next = actor;
        D_001F25F4 = actor;
    } else {
        D_001F25F8 = actor;
        D_001F25F4 = actor;
    }
    actor->next = 0;
}
