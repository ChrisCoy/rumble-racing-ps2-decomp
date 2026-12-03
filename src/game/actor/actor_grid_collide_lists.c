/* @orig func_0016D8D0 0x0016D8D0 */
#include "ps2types.h"

/*
 * Collision/interaction check between two linked lists of entities.
 *
 * Iterates through two entity linked lists via next pointers at offset 0xa4.
 * Checks interaction flags (offset 0xd4). If flag bit 3 (0x8) is set on either,
 * tests if flag 0x02000000 is set; if so, calls the entity callback at offset 0xac.
 * When callbacks succeed (or are not required), invokes func_0016D9D0 to handle the pair.
 */

struct Entity {
    u8 pad0[0xa4];
    struct Entity *next;     /* 0xa4 */
    u8 pad1[4];
    s32 (*callback)(s32, struct Entity *, struct Entity *, s32); /* 0xac */
    u8 pad2[0x24];
    u32 flags;               /* 0xd4 */
};

extern void actor_collide_pair(struct Entity *a, struct Entity *b, u32 flags);

void actor_grid_collide_lists(struct Entity *listA, struct Entity *listB) {
    struct Entity *currA;
    struct Entity *currB;

    for (currA = listA; currA != NULL; currA = currA->next) {
        u32 flagsA = currA->flags;
        u32 maskA = flagsA & 0x02000000;

        for (currB = listB; currB != NULL; currB = currB->next) {
            u32 combinedFlags = flagsA | currB->flags;

            if (combinedFlags & 8) {
                if (maskA != 0) {
                    if (currA->callback(7, currA, currB, 0) == 0) {
                        continue;
                    }
                }

                if (currB->flags & 0x02000000) {
                    if (currB->callback(7, currB, currA, 0) == 0) {
                        continue;
                    }
                }

                actor_collide_pair(currA, currB, combinedFlags);
            }
        }
    }
}
