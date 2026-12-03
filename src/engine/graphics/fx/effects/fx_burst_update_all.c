#include "ps2types.h"

struct FxBurstNode {
    struct FxBurstNode *next;
};

extern struct FxBurstNode *D_001F31B4;
extern void fx_burst_update(f32 dt, struct FxBurstNode *node);
extern void fx_burst_sweep_dead(void); /* func_001A9CC0 */

/*
 * fx_burst_update_all (@orig func_001A9D50)
 *
 * Steps every active burst FX node by dt, then sweeps dead instances.
 */
void fx_burst_update_all(f32 dt)
{
    struct FxBurstNode *curr = D_001F31B4;

    while (curr != NULL) {
        fx_burst_update(dt, curr);
        curr = curr->next;
    }

    fx_burst_sweep_dead();
}
