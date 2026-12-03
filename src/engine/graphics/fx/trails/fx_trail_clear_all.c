/* @orig func_001AB3D0 0x001AB3D0 */
#include "ps2types.h"

typedef struct FxTrailNode {
    struct FxTrailNode *next;
} FxTrailNode;

extern FxTrailNode *D_001F31B8;
extern void fx_bolt_emitter_destroy(FxTrailNode *trail);

/* Destroys every FX trail in the global list and resets the head pointer to NULL. */
void fx_trail_clear_all(void) {
    FxTrailNode *curr = D_001F31B8;
    while (curr != NULL) {
        FxTrailNode *next = curr->next;
        fx_bolt_emitter_destroy(curr);
        curr = next;
    }
    D_001F31B8 = NULL;
}
