/* @orig func_0016C770 0x0016C770 */
#include "ps2types.h"
#include "game/actor.h"

extern Actor *D_001F25F8; /* actor list head */

extern void script_event_set_count(s32 target_id, s32 msg_a, u32 msg_b); /* func_00127410 */
extern void fx_emitter_on_actor_msg(s32 target_id, s32 msg_a); /* func_001343A0 */
extern void actor_send_msg(Actor *actor, s32 msg_a, u32 msg_b, s32 allow_overflow); /* func_0016C700 */
extern void actor_prop_on_broadcast(s32 target_id, s32 msg_a); /* func_001BDB50 */

/**
 * actor_broadcast_msg - dispatch global event codes (0x66/0x7E/0x7F) and broadcast a message to matching actors.
 *
 * Walks the global actor list D_001F25F8 and calls actor_send_msg on every live actor whose
 * tag_id (+0xC0) matches `target_id`.
 * Caller: func_00126AD0.
 * @orig func_0016C770
 */
void actor_broadcast_msg(u16 target_id, s32 msg_a, u32 msg_b) {
    Actor *curr;

    if (msg_a == 0x7F) {
        actor_prop_on_broadcast(target_id, msg_a);
    } else if (msg_a == 0x66) {
        fx_emitter_on_actor_msg(target_id, msg_a);
        return;
    } else if (msg_a == 0x7E) {
        script_event_set_count(target_id, msg_a, msg_b);
        return;
    }

    for (curr = D_001F25F8; curr != NULL; curr = curr->next) {
        if (curr->tag_id == target_id && curr->id != 0) {
            actor_send_msg(curr, msg_a, msg_b, 1);
        }
    }
}
