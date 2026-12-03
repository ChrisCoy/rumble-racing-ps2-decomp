/* @orig func_0016C850 0x0016C850 */
#include "ps2types.h"
#include "game/actor.h"

extern Actor *D_001F25F8; /* gp+0x0f08: actor list head */
extern void actor_send_msg(Actor *actor, u32 msg_a, u32 msg_b, s32 allow_overflow); /* func_0016C700 */

/**
 * actor_broadcast_by_group_a - send (msg_a, msg_b) to every live actor matching u8 group_a (+0xC7).
 *
 * Caller: func_00126AD0.
 * @orig func_0016C850
 */
void actor_broadcast_by_group_a(u32 target_group, u32 msg_a, u32 msg_b)
{
    Actor *actor = D_001F25F8;
    while (actor != NULL) {
        if ((u32)actor->group_a == target_group && actor->id != 0) {
            actor_send_msg(actor, msg_a, msg_b, 1);
        }
        actor = actor->next;
    }
}
