/* @orig func_001AB290 0x001AB290 */
#include "ps2types.h"

#define FX_TRAIL_FLAG_DEAD 0x80000000U

typedef struct FxTrailNode {
    struct FxTrailNode *next;
    u32                 flags;
} FxTrailNode;

extern FxTrailNode *D_001F31B8; /* active FX trail list head ($gp+0x1AC8) */
extern void fx_bolt_emitter_destroy(FxTrailNode *trail);

/* Unlinks and destroys all FX trails marked with FX_TRAIL_FLAG_DEAD. */
void fx_trail_sweep_dead(void) {
    FxTrailNode *curr = D_001F31B8;
    FxTrailNode *prev = NULL;

    while (curr != NULL) {
        FxTrailNode *next = curr->next;
        if ((curr->flags & FX_TRAIL_FLAG_DEAD) != 0) {
            if (prev != NULL) {
                prev->next = next;
            } else {
                D_001F31B8 = next;
            }
            fx_bolt_emitter_destroy(curr);
        } else {
            prev = curr;
        }
        curr = next;
    }
}
