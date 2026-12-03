/* @orig func_001AB380 0x001AB380 */
#include "ps2types.h"

typedef struct FxTrailNode {
    struct FxTrailNode *next;
} FxTrailNode;

extern FxTrailNode *D_001F31B8;
extern void fx_trail_render_segments(FxTrailNode *trail);

/* Renders all active FX trails in the global trail list. */
void fx_trail_render_all(void) {
    FxTrailNode *curr = D_001F31B8;
    while (curr != NULL) {
        fx_trail_render_segments(curr);
        curr = curr->next;
    }
}
