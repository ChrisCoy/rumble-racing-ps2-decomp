#include "ps2types.h"

/*
 * fx_wave_clear_all (@orig func_001D7B50)
 *
 * Frees every active wave FX node on D_000044A0 and resets the list head to 0.
 */
void fx_wave_clear_all(void)
{
    extern void fx_wave_free(void *node); /* func_001D7790 */
    extern s32 *D_000044A0;

    s32 *node = D_000044A0;
    while (node != 0) {
        s32 *next = (s32 *)*node;
        fx_wave_free(node);
        node = next;
    }
    D_000044A0 = 0;
}
