/* @orig func_00153150 0x00153150 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern void phys_pair_resolve(f32 param, void *objA, void *objB);

/*
 * Struct definitions based on field accesses:
 * Object pointer has:
 *  - offset 0x0C: pointer to sub-struct with u32/flags at 0x144
 *  - offset 0x1C: flags (bit 0x01000000 tested)
 */
struct SubObj {
    u8 pad00[0x144];
    u32 flags;
};

struct Obj {
    u8 pad00[0x0C];
    struct SubObj *sub;
    u8 pad10[0x0C];
    u32 flags;
};

struct Pair {
    struct Obj *a;
    struct Obj *b;
};

/*
 * Globals:
 * gp - 0x6F0: count of pairs
 * gp - 0x6E0: array of pairs
 */
extern s32 D_001F1000;
extern struct Pair D_001F1010[];

/*
 * func_00153150
 *
 * Processes a list of object pairs up to a budget of 20 operations.
 * Passes:
 *  1. Priority pass: calls func_00152D90 for pairs where either object has flag 0x01000000 set.
 *  2. Secondary pass: calls func_00152D90 for remaining pairs where neither has flag 0x01000000,
 *     and at least one object has bit 0 cleared in sub->flags. Stops if budget runs out.
 * Finally resets the pair count to 0.
 */
void phys_pairs_solve_all(f32 param) {
    s32 remaining = 20;
    s32 i;

    for (i = 0; i < D_001F1000; i++) {
        struct Obj *a = D_001F1010[i].a;
        struct Obj *b = D_001F1010[i].b;

        if ((a->flags & 0x01000000) != 0 || (b->flags & 0x01000000) != 0) {
            phys_pair_resolve( param, a, b);
            remaining--;
        }
    }

    for (i = 0; i < D_001F1000; i++) {
        struct Obj *a = D_001F1010[i].a;
        struct Obj *b;

        if ((a->flags & 0x01000000) != 0) {
            continue;
        }

        b = D_001F1010[i].b;
        if ((b->flags & 0x01000000) != 0) {
            continue;
        }

        if ((a->sub->flags & 1) == 0 || (b->sub->flags & 1) == 0) {
            phys_pair_resolve( param, a, b);
            remaining--;
            if (remaining <= 0) {
                break;
            }
        }
    }

    D_001F1000 = 0;
}
