#include "ps2types.h"

extern void *fx_wave_alloc(void *cfg); /* func_001D7660 */
extern void *D_001F5B90;               /* active wave FX list head (gp+0x44a0) */

/*
 * fx_wave_spawn (@orig func_001D79D0)
 *
 * Allocates an expanding wave FX node via fx_wave_alloc(cfg) and prepends it
 * to the active list at D_001F5B90. Returns the new node or NULL.
 */
void *fx_wave_spawn(void *cfg)
{
    void **node;

    node = (void **)fx_wave_alloc(cfg);
    if (node != NULL) {
        if (D_001F5B90 != NULL) {
            *node = D_001F5B90;
        }
        D_001F5B90 = (void *)node;
    }

    return (void *)node;
}
