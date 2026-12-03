#include "ps2types.h"

struct FxWaveNode {
    struct FxWaveNode *next;  /* 0x00 */
    u8 pad[0x1c];             /* 0x04 */
    u32 flags;                /* 0x20: bit 31 = dead */
};

extern struct FxWaveNode *D_000044A0;
extern void fx_wave_free(struct FxWaveNode *node); /* func_001D7790 */

/*
 * fx_wave_sweep_dead (@orig func_001D7A10)
 *
 * Walks the active wave FX list at D_000044A0 (gp+0x44A0), unlinking and
 * freeing any node whose flags (+0x20) has bit 31 set.
 */
void fx_wave_sweep_dead(void)
{
    struct FxWaveNode *curr = D_000044A0;
    struct FxWaveNode *prev = (struct FxWaveNode *)0;

    if (curr == (struct FxWaveNode *)0) {
        return;
    }

    while (curr != (struct FxWaveNode *)0) {
        struct FxWaveNode *next = curr->next;
        if ((curr->flags & 0x80000000U) != 0) {
            if (prev != (struct FxWaveNode *)0) {
                prev->next = next;
            } else {
                D_000044A0 = next;
            }
            fx_wave_free(curr);
        } else {
            prev = curr;
        }
        curr = next;
    }
}
