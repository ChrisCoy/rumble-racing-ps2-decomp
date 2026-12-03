/* @orig func_00152D30 0x00152D30 */
#include "ps2types.h"

struct PhysBodyPair {
    void *body_a;
    void *body_b;
};

extern s32 D_001F1000;
extern struct PhysBodyPair D_001F1010[];

/**
 * Appends a colliding physics body pair `(body_a, body_b)` to the pending pair
 * list D_001F1010 (count in D_001F1000, capacity 256) if both are non-NULL.
 *
 * @orig func_00152D30
 */
void phys_pairs_push(void *body_a, void *body_b)
{
    if (body_a == NULL || body_b == NULL) {
        return;
    }
    if (D_001F1000 < 256) {
        D_001F1010[D_001F1000].body_a = body_a;
        D_001F1010[D_001F1000].body_b = body_b;
        D_001F1000++;
    }
}
