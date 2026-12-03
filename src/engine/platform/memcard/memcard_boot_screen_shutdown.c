/* @orig func_00167860 0x00167860 */
#include "ps2types.h"

extern void heap_free(u32 ptr);
extern void ui_select_bimg(s32 idx);
extern void particle_sys_shutdown(void);
extern void scene_shutdown(void);
extern void frontend_sys_shutdown(void);

extern u32 D_001F2084; /* 0x994($gp) */
extern u32 D_001F207C; /* 0x98c($gp) */

/**
 * Shuts down the boot memory card check screen: frees its splash/dialog buffers,
 * clears the background image, and shuts down particle, scene, and frontend systems.
 *
 * @orig func_00167860
 */
void memcard_boot_screen_shutdown(void)
{
    heap_free(D_001F2084);
    heap_free(D_001F207C);
    ui_select_bimg(-1);
    particle_sys_shutdown();
    scene_shutdown();
    frontend_sys_shutdown();
}
