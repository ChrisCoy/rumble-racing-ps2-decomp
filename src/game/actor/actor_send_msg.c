/* @orig func_0016C700 0x0016C700 */
#include "ps2types.h"
#include "game/actor.h"

extern s32 actor_msg_queue_overflow(Actor *actor, u8 msg_a, u8 msg_b); /* func_0016C680 */

/**
 * actor_send_msg - deliver (msg_a, msg_b) to the first empty slot in actor->inbox[4].
 *
 * If all 4 inbox slots are full and `allow_overflow` != 0, falls back to actor_msg_queue_overflow.
 * Returns 1 if delivered/queued, 0 otherwise.
 * 3 callers (actor_broadcast_msg, func_0016C850, func_0016C8E0).
 * @orig func_0016C700
 */
s32 actor_send_msg(Actor *actor, u8 msg_a, u8 msg_b, s32 allow_overflow) {
    s32 i;
    for (i = 0; i < 4; i++) {
        if (actor->inbox[i].msg_a == 0) {
            actor->inbox[i].msg_a = msg_a;
            actor->inbox[i].msg_b = msg_b;
            return 1;
        }
    }

    if (allow_overflow != 0) {
        return actor_msg_queue_overflow(actor, msg_a, msg_b);
    }

    return 0;
}
