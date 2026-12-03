/* @orig func_001B9930 0x001B9930 */
#include "ps2types.h"

#define FX_RING_FLAG_DEAD 0x80000000U

typedef struct FxRingNode {
    struct FxRingNode *next;
    u32                flags;
} FxRingNode;

extern FxRingNode *D_001F4AC4; /* active glow/ring FX list head */
extern void fx_ring_destroy(void *node);

/* Unlinks and destroys all ring/glow FX nodes marked with FX_RING_FLAG_DEAD. */
void fx_ring_sweep_dead(void) {
    FxRingNode *node = D_001F4AC4;
    FxRingNode *prev = NULL;

    if (node == NULL) {
        return;
    }

    do {
        FxRingNode *next = node->next;
        if (node->flags & FX_RING_FLAG_DEAD) {
            if (prev != NULL) {
                prev->next = next;
            } else {
                D_001F4AC4 = next;
            }
            fx_ring_destroy(node);
        } else {
            prev = node;
        }
        node = next;
    } while (node != NULL);
}
