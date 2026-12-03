/* @orig func_0016D7C0 0x0016D7C0 */
#include "ps2types.h"

typedef struct ActorGridNode {
    u8                    _pad_00[0xa4];
    struct ActorGridNode *bucket_next; /* 0xA4 */
    u8                    _pad_a8[4];
    s32 (*class_fn)(s32, struct ActorGridNode *, struct ActorGridNode *, s32); /* 0xAC */
    u8                    _pad_b0[0x24];
    u32                   flags;       /* 0xD4 */
} ActorGridNode;

extern void actor_collide_pair(void *actor_a, void *actor_b);

/* Tests all actor pairs within one spatial-hash bucket, invoking op-7 filters and func_0016D9D0. */
void actor_grid_collide_bucket(ActorGridNode *head)
{
    ActorGridNode *a;
    ActorGridNode *b;
    u32 flags_a;
    u32 combined;

    for (a = head; a != NULL; a = a->bucket_next) {
        flags_a = a->flags;
        for (b = a->bucket_next; b != NULL; b = b->bucket_next) {
            combined = flags_a | b->flags;
            if ((combined & 8) == 0) {
                continue;
            }
            if ((flags_a & 0x02000000) != 0) {
                if (a->class_fn(7, a, b, 0) == 0) {
                    continue;
                }
            }
            if ((b->flags & 0x02000000) != 0) {
                if (b->class_fn(7, b, a, 0) == 0) {
                    continue;
                }
            }
            actor_collide_pair(a, b);
        }
    }
}
