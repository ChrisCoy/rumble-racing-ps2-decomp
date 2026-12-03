#include "ps2types.h"

extern void func_001CB780(void);
extern void (**D_001E9AB8)(void);

/*
 * gfx_set_o3d_hook (@orig func_001CC0B0)
 *
 * Installs or clears the O3D per-draw hook callback at *D_001E9AB8.
 */
void gfx_set_o3d_hook(s32 enable)
{
    if (enable != 0) {
        *D_001E9AB8 = func_001CB780;
    } else {
        *D_001E9AB8 = 0;
    }
}
