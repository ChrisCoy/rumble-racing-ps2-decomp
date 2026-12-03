/* @orig func_0016C2C0 0x0016C2C0 */
#include "ps2types.h"

extern void spawner_on_actor_destroyed(void *actor);
extern void actor_pool_free(void *actor);

struct ActorNode {
    u8 pad_00[0xa0];
    struct ActorNode *next;                     /* 0xa0 */
    u8 pad_a4[0x8];
    void (*dispatch)(s32, void *, s32, s32);    /* 0xac */
    s32 state;                                  /* 0xb0 */
    u8 pad_b4[0x20];
    u32 flags;                                  /* 0xd4 */
};

extern struct ActorNode *D_001F25F8;
extern struct ActorNode *D_001F25F4;

/*
 * Sweeps the active actor linked list for destroyed actors (state <= 0).
 * Actors at state == -1 notify their spawner if flagged, receive msg 5
 * (destroy), are unlinked from the list, and are returned to the actor pool.
 * Actors at state == 0 are transitioned to -1 for next-frame cleanup.
 */
void actor_sweep_destroyed(void)
{
    struct ActorNode *prev = NULL;
    struct ActorNode *curr = D_001F25F8;

    if (curr == NULL) {
        return;
    }

    do {
        struct ActorNode *next = curr->next;

        if (curr->state <= 0) {
            if (curr->state == -1) {
                if (curr->flags & 0x40000000) {
                    spawner_on_actor_destroyed(curr);
                }

                curr->dispatch(5, curr, 0, 0);

                if (prev == NULL) {
                    D_001F25F8 = curr->next;
                } else {
                    prev->next = curr->next;
                }

                if (curr->next == NULL) {
                    D_001F25F4 = prev;
                }

                actor_pool_free(curr);
                curr = prev;
            } else {
                curr->state = -1;
                curr = prev;
            }
        }

        prev = curr;
        curr = next;
    } while (curr != NULL);
}
