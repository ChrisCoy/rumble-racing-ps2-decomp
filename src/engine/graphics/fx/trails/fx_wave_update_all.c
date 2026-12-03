#include "ps2types.h"

struct FxWaveNode {
    struct FxWaveNode *next;
};

#define FX_WAVE_LIST_HEAD ((struct FxWaveNode *)GP32(0x44A0))

extern void fx_wave_update(struct FxWaveNode *node, f32 dt); /* func_001D77A0 */
extern void fx_wave_sweep_dead(void);                        /* func_001D7A10 */

/*
 * fx_wave_update_all (@orig func_001D7AA0)
 *
 * Steps every active wave FX node by dt, then sweeps expired nodes.
 */
void fx_wave_update_all(f32 dt)
{
    struct FxWaveNode *curr;

    for (curr = FX_WAVE_LIST_HEAD; curr != NULL; curr = curr->next) {
        fx_wave_update(curr, dt);
    }

    fx_wave_sweep_dead();
}
