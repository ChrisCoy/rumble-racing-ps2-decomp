#include "ps2types.h"

struct FxWaveNode {
    struct FxWaveNode *next;
};

extern struct FxWaveNode *D_001F5B90;                      /* gp+0x44a0 */
extern void fx_wave_queue_render(struct FxWaveNode *node); /* func_001D7850 */

/*
 * fx_wave_render_all (@orig func_001D7B00)
 *
 * Queues every active wave FX node on D_001F5B90 for rendering.
 */
void fx_wave_render_all(void)
{
    struct FxWaveNode *curr = D_001F5B90;
    while (curr != NULL) {
        fx_wave_queue_render(curr);
        curr = curr->next;
    }
}
