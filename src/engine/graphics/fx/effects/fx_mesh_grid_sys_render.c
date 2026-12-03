/* @orig func_001C0410 0x001C0410 */
#include "ps2types.h"

extern s32 D_001F4B50;
extern void fx_mesh_grid_render(u8 *grid);

/**
 * Renders the active global mesh-grid FX (D_001F4B50) via fx_mesh_grid_render
 * if non-zero.
 *
 * @orig func_001C0410
 */
void fx_mesh_grid_sys_render(void)
{
    if (D_001F4B50 != 0) {
        fx_mesh_grid_render((u8 *)D_001F4B50);
    }
}
