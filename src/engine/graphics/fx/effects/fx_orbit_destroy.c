/* @orig func_001CD6D0 0x001CD6D0 */
#include "ps2types.h"

extern void fx_spark_emitter_destroy(void *child);
extern void heap_free(void *ptr);

/* Destroys all child FX elements of an orbiting-FX group and frees the group struct. */
void fx_orbit_destroy(u8 *orbit_fx)
{
    s32 i;
    u8 *entry;
    s32 count;

    entry = orbit_fx;
    count = *(s32 *)(orbit_fx + 0x80);

    for (i = 0; i < count; i++) {
        void *child = *(void **)(entry + 0x20);
        if (child != NULL) {
            fx_spark_emitter_destroy(child);
        }
        entry += 0x20;
    }

    heap_free(orbit_fx);
}
