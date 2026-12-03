/* @orig func_0016C970 0x0016C970 */
#include "ps2types.h"
#include "game/actor.h"

extern Actor *D_00000F08; /* gp+0x0f08: actor list head */

/**
 * actor_query_by_tag - find the first actor matching `tag_id` (+0xC0) and invoke class_fn(9, actor, prop, 0).
 *
 * Returns the callback result, or 0 if no actor matches. Caller: func_00126AD0.
 * @orig func_0016C970
 */
s32 actor_query_by_tag(u32 tag_id, s32 prop) {
    Actor *actor = D_00000F08;
    while (actor != NULL) {
        if (actor->tag_id == tag_id) {
            return (s32)actor->class_fn(9, actor, (void *)prop, 0);
        }
        actor = actor->next;
    }
    return 0;
}
