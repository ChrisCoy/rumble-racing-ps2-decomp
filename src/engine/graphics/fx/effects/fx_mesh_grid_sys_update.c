/* @orig func_001C03E0 0x001C03E0 */
#include "ps2types.h"

extern s32 D_001F4B50;
extern void fx_mesh_grid_noop(void);

/**
 * Per-frame update hook for the mesh-grid FX subsystem (invokes fx_mesh_grid_noop
 * when the active handle D_001F4B50 is non-zero).
 *
 * @orig func_001C03E0
 */
void fx_mesh_grid_sys_update(void)
{
    if (D_001F4B50 != 0) {
        fx_mesh_grid_noop();
    }
}
