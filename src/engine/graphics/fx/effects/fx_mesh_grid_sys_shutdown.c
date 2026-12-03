/* @orig func_001461B0 0x001461B0 */
#include "ps2types.h"

extern void fx_mesh_grid_destroy(void *handle); /* func_001BFE10 */

/**
 * Releases the global mesh-grid FX handle stored in gp-relative slot -0x7D4
 * (D_001F0F1C) and clears the slot.
 *
 * @orig func_001461B0
 */
void fx_mesh_grid_sys_shutdown(void)
{
    fx_mesh_grid_destroy((void *)GP32(-0x7D4));
    GP32(-0x7D4) = 0;
}
