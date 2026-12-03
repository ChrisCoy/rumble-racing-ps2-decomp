/* @orig func_0016C8E0 0x0016C8E0 */
#include "ps2types.h"
#include "game/actor.h"

extern Actor *D_00000F08; /* gp+0x0f08: actor list head */
extern void actor_send_msg(Actor *actor, u32 msg_a, u32 msg_b, s32 allow_overflow); /* func_0016C700 */

/**
 * actor_broadcast_by_group_b - send (msg_a, msg_b) to every live actor matching u8 group_b (+0xC8).
 *
 * Caller: func_00126AD0.
 * @orig func_0016C8E0
 */
void actor_broadcast_by_group_b(u32 target_group, u32 msg_a, u32 msg_b) {
    Actor *curr = D_00000F08;
    while (curr != NULL) {
        if ((u32)curr->group_b == target_group && curr->id != 0) {
            actor_send_msg(curr, msg_a, msg_b, 1);
        }
        curr = curr->next;
    }
}
