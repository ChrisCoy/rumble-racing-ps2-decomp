/* @orig func_0016BDE0 0x0016BDE0 */
#include "ps2types.h"
#include "game/actor.h"

typedef struct ActorDamageNode {
    u8                      _pad_00[0xa0];
    struct ActorDamageNode *next;     /* 0xA0 */
    u8                      _pad_a4[8];
    void (*class_fn)(s32, struct ActorDamageNode *, s32, s32); /* 0xAC */
    s32                     id;       /* 0xB0 */
    u8                      _pad_b4[0x10];
    s16                     hp;       /* 0xC4 */
} ActorDamageNode;

_Static_assert(__builtin_offsetof(ActorDamageNode, class_fn) == 0xAC, "class_fn");
_Static_assert(__builtin_offsetof(ActorDamageNode, id) == 0xB0, "id");
_Static_assert(__builtin_offsetof(ActorDamageNode, hp) == 0xC4, "hp");

extern ActorDamageNode *D_001F25F8;

/* Dispatches op 4 (destroyed/damaged) to every live actor whose HP has dropped below zero. */
void actor_dispatch_damaged(void) {
    ActorDamageNode *actor = D_001F25F8;

    while (actor != NULL) {
        if (actor->id > 0 && actor->hp < 0) {
            actor->class_fn(4, actor, 0, 0);
        }
        actor = actor->next;
    }
}
