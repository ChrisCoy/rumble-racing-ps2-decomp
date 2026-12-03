#include "ps2types.h"

typedef struct FxObjLink {
    struct FxObjLink *next;
} FxObjLink;

extern FxObjLink *D_001F0F14; /* -0x7dc($gp) */

extern void fx_particle_sim_update(f32 dt, FxObjLink *node); /* func_00131E30 */
extern void fx_emitters_update_all(f32 dt); /* func_00134680 */
extern void fx_obj_sweep_dead(void);        /* func_00134270 */

/* Advances all active 3D FX objects and emitters by `dt` and sweeps dead objects. */
void fx_update_all(f32 dt)
{
    FxObjLink *curr = D_001F0F14;

    while (curr != NULL) {
        fx_particle_sim_update(dt, curr);
        curr = curr->next;
    }

    fx_emitters_update_all(dt);
    fx_obj_sweep_dead();
}
