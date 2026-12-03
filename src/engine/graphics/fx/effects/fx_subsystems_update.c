/* @orig func_001358F0 0x001358F0 */
#include "ps2types.h"

extern void skidmark_sys_update(f32 dt);
extern void fx_update_all(f32 dt);
extern void fx_spark_update_all(f32 dt);
extern void fx_vortex_update(void *obj, f32 dt);
extern void fx_burst_update_all(f32 dt);
extern void fx_trail_update_all(f32 dt);
extern void fx_ring_update_all(f32 dt);
extern void fx_mesh_grid_sys_update(void);
extern void debris_update_all(f32 dt);
extern void fx_orbit_update_all(f32 dt);
extern void fx_wave_update_all(f32 dt);
extern void phys_world_step(f32 dt);

extern s32 D_001F26E0; /* active light/flare rig handle ($gp+0xFF0) */

/* Steps all per-frame 3D FX, trail, particle, and physics-world subsystems by dt. */
void fx_subsystems_update(f32 dt) {
    skidmark_sys_update(dt);
    fx_update_all(dt);
    fx_spark_update_all(dt);
    if (D_001F26E0 != 0) {
        fx_vortex_update((void *)D_001F26E0, dt);
    }
    fx_burst_update_all(dt);
    fx_trail_update_all(dt);
    fx_ring_update_all(dt);
    fx_mesh_grid_sys_update();
    debris_update_all(dt);
    fx_orbit_update_all(dt);
    fx_wave_update_all(dt);
    phys_world_step(dt);
}
