/* @orig func_001CDC60 0x001CDC60 */
#include "ps2types.h"

extern void fx_orbit_render(void *node);
extern void *D_001F5610; /* active orbiting-FX list head */

/* Renders all active orbiting-FX groups in the global list. */
void fx_orbit_render_all(void)
{
    void **node = (void **)D_001F5610;
    while (node != NULL) {
        fx_orbit_render(node);
        node = (void **)*node;
    }
}
