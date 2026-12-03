/* @orig func_0016C680 0x0016C680 */
#include "ps2types.h"
#include "game/actor.h"

typedef struct ActorOverflowMsg {
    u8 msg_a;
    u8 msg_b;
    u16 timer;            /* 0x02: initialized to 600 (0x258) */
    Actor *actor;         /* 0x04 */
    s32 actor_id;         /* 0x08 */
} ActorOverflowMsg;

extern u32 D_001F2464;                /* 16-bit occupancy mask */
extern ActorOverflowMsg D_001F2470[]; /* 16 overflow message slots */

/**
 * actor_msg_queue_overflow - queue an actor message in the 16-slot overflow pool (600-tick timeout).
 *
 * Returns 1 on success, or 0 if all 16 slots are occupied. Caller: actor_send_msg.
 * @orig func_0016C680
 */
s32 actor_msg_queue_overflow(Actor *actor, u8 msg_a, u8 msg_b) {
    u32 mask = D_001F2464;
    ActorOverflowMsg *slot;
    u32 bit;

    if (mask == 0xFFFF) {
        return 0;
    }

    slot = D_001F2470;
    bit = 1;
    do {
        if ((mask & bit) == 0) {
            break;
        }
        slot++;
        bit <<= 1;
    } while (1);

    D_001F2464 = D_001F2464 | bit;
    slot->actor = actor;
    slot->msg_a = msg_a;
    slot->msg_b = msg_b;
    slot->actor_id = actor->id;
    slot->timer = 0x258;

    return 1;
}
