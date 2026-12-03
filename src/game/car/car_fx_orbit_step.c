/* @orig func_00135B30 0x00135B30 */
#include "ps2types.h"

extern void fx_orbit_update(f32 dt, void *orbit_fx);

/* Steps a car's attached orbiting FX (+0x104) when active (+0x108), then clears the frame trigger. */
void car_fx_orbit_step(f32 dt, u8 *car_fx)
{
    if (*(void **)(car_fx + 0x108) != NULL) {
        void *orbit_fx = *(void **)(car_fx + 0x104);
        if (orbit_fx != NULL) {
            fx_orbit_update(dt, orbit_fx);
        }
    }
    *(u32 *)(car_fx + 0x108) = 0;
}
