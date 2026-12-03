/* @orig func_001304B0 0x001304B0 */
#include "ps2types.h"

extern void fx_o3d_ring_destroy(void *ring);
extern void heap_free(void *ptr);

/* Destroys a particle FX object's 'o3d ' ring (+0x180), particle array (+0x184), and the object itself. */
void fx_obj_destroy_particles(void *fx_obj)
{
    void **fields = (void **)fx_obj;
    if (fields[0x180 / sizeof(void *)]) {
        fx_o3d_ring_destroy(fields[0x180 / sizeof(void *)]);
    }
    if (fields[0x184 / sizeof(void *)]) {
        heap_free(fields[0x184 / sizeof(void *)]);
    }
    heap_free(fx_obj);
}
