#include "ps2types.h"

typedef struct FxEmitterLink {
    struct FxEmitterLink *next;
} FxEmitterLink;

extern FxEmitterLink *D_001F0F10;
extern void fx_emitter_update(FxEmitterLink *emitter, f32 dt); /* func_001343D0 */

/* Advances every active 3D FX emitter in D_001F0F10 by `dt` seconds. */
void fx_emitters_update_all(f32 dt)
{
    FxEmitterLink *curr;

    for (curr = D_001F0F10; curr != NULL; curr = curr->next) {
        fx_emitter_update(curr, dt);
    }
}
