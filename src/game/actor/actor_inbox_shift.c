/* @orig func_0016BE50 0x0016BE50 */
#include "ps2types.h"

typedef struct ActorInboxPair {
    u8 msg;
    u8 arg;
} ActorInboxPair;

typedef struct ActorInboxView {
    u8             _pad_00[0xb6];
    ActorInboxPair slots[4]; /* 0xB6..0xBD (1-based index into +0xB8..+0xBF) */
    u8             tail_msg; /* 0xBE */
} ActorInboxView;

/* Compacts an actor's 4-slot message inbox after consuming slot `idx` and clears the tail byte. */
void actor_inbox_shift(ActorInboxView *actor, s32 idx) {
    s32 i;
    for (i = idx + 1; i < 4; i++) {
        u8 msg = actor->slots[i + 1].msg;
        u8 arg = actor->slots[i + 1].arg;
        actor->slots[i].msg = msg;
        actor->slots[i].arg = arg;
    }
    actor->tail_msg = 0;
}
