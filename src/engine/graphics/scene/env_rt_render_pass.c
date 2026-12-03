/* @orig func_001BD270 0x001BD270 */
#include "ps2types.h"

extern u8 *D_001ED120;
extern void fx_glow_billboard_render(u8 *rt_mgr, u8 *sub);
extern void fx_weather_render(void);
extern void fx_env_particles_render(void);

/* Dispatches the active environment render-target pass based on mode byte +0x192C (3/4/default). */
void env_rt_render_pass(void)
{
    u8 *rt_mgr = D_001ED120;
    if (rt_mgr[0x1b80] != 0) {
        u8 mode = rt_mgr[0x192c];
        if (mode == 4 || mode == 3) {
            if (mode == 3) {
                fx_glow_billboard_render(rt_mgr, rt_mgr + 0x10);
            }
            fx_weather_render();
        } else {
            fx_env_particles_render();
        }
    }
}
