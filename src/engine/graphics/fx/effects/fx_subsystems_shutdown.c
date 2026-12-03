/* @orig func_00135A90 0x00135A90 */
#include "ps2types.h"

/*
 * Disassembly note:
 * 00135A94: 7fbf0000 -> sd $ra, 0($sp)
 * 00135B1C: 7bbf0000 -> ld $ra, 0($sp)
 * The disassembler printed MMI/MSA mnemonic aliases for 64-bit store/load of $ra.
 *
 * GP-relative globals:
 * -0x7d8($gp): D_001F0F18 (or pointer/flag passed to func_001BFE10 and cleared)
 *  0xff0($gp): D_001F26E0 / D_... (passed to func_001709C0 if non-zero)
 */

extern void* D_001F0F18;
extern void* D_001F26E0;

extern void fx_mesh_grid_destroy(void* ptr);
extern void fx_wave_sys_shutdown(void);
extern void fx_orbit_sys_shutdown(void);
extern void fx_spark_sys_shutdown(void);
extern void fx_lists_reset(void);
extern void skidmark_sys_shutdown(void);
extern void fx_vortex_destroy(void* ptr);
extern void fx_burst_sys_shutdown(void);
extern void debris_sys_shutdown(void);
extern void fx_ring_sys_shutdown(void);
extern void fx_trail_sys_shutdown(void);
extern void fx_tube_sys_shutdown(void);
extern void phys_world_shutdown(void);

/*
 * Subsystem teardown / cleanup sequence:
 * Frees/resets allocated resources and shuts down various subsystems.
 */
void fx_subsystems_shutdown(void) {
    if (D_001F0F18 != NULL) {
        fx_mesh_grid_destroy(D_001F0F18);
        D_001F0F18 = NULL;
    }

    fx_wave_sys_shutdown();
    fx_orbit_sys_shutdown();
    fx_spark_sys_shutdown();
    fx_lists_reset();
    skidmark_sys_shutdown();

    if (D_001F26E0 != NULL) {
        fx_vortex_destroy(D_001F26E0);
    }

    fx_burst_sys_shutdown();
    debris_sys_shutdown();
    fx_ring_sys_shutdown();
    fx_trail_sys_shutdown();
    fx_tube_sys_shutdown();
    phys_world_shutdown();
}
