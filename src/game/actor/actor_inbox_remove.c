/* @orig func_0016C9F0 0x0016C9F0 */
#include "ps2types.h"
#include "game/actor.h"

/* 1-based view (base at +0xB6 so slots[1..4] alias Actor.inbox[0..3]) matches original shift loop. */
typedef struct ActorInboxView {
    u8 pad[0xB6];
    ActorMsgSlot slots[4];
} ActorInboxView;

/**
 * actor_inbox_remove - remove slot `index` from an actor's 4-slot message inbox (+0xB8) by shifting left.
 *
 * @orig func_0016C9F0
 */
void actor_inbox_remove(ActorInboxView *actor, s32 index) {
    s32 i = index + 1;

    if (i < 4) {
        ActorMsgSlot *slot = &actor->slots[i];
        do {
            u8 msg_a = slot[1].msg_a;
            u8 msg_b = slot[1].msg_b;
            slot[0].msg_a = msg_a;
            slot[0].msg_b = msg_b;
            slot++;
            i++;
        } while (i < 4);
    }
    actor->slots[i].msg_a = 0;
}
