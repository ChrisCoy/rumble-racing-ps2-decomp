/* @orig func_00135D90 0x00135D90 */
#include "ps2types.h"

extern void fx_orbit_destroy(void *orbit_fx);

/* Destroys a car's attached orbiting FX group (+0x104) if present and nulls the pointer. */
void car_fx_orbit_clear(u8 *car_fx)
{
    void **slot = (void **)(car_fx + 0x104);
    void *orbit_fx = *slot;
    if (orbit_fx != NULL) {
        fx_orbit_destroy(orbit_fx);
        *slot = NULL;
    }
}
