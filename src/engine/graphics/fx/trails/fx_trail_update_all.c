/* @orig func_001AB320 0x001AB320 */
#include "ps2types.h"

typedef struct FxTrailNode {
    struct FxTrailNode *next;
} FxTrailNode;

extern FxTrailNode *D_001F31B8;
extern void fx_bolt_emitter_update(f32 dt, FxTrailNode *trail);
extern void fx_trail_sweep_dead(void);

/* Advances all active FX trails by dt and sweeps any expired trails. */
void fx_trail_update_all(f32 dt) {
    FxTrailNode *trail = D_001F31B8;
    while (trail != NULL) {
        fx_bolt_emitter_update(dt, trail);
        trail = trail->next;
    }
    fx_trail_sweep_dead();
}
