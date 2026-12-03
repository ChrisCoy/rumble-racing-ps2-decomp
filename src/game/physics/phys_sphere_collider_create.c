#include "ps2types.h"

extern void *heap_alloc(u32 size, u32 align, u32 flags);       /* func_00120E60 */
extern s32 phys_sphere_collider_init(void *collider, u32 cfg); /* func_0014DD90 */
extern void heap_free(void *ptr);                              /* func_00121230 */

#define PHYS_SPHERE_COLLIDER_SIZE 0x200

/*
 * phys_sphere_collider_create (@orig func_0014DE10)
 *
 * Allocates a 0x200-byte sphere collider and initializes it from `cfg`,
 * freeing and returning NULL on initialization failure.
 */
void *phys_sphere_collider_create(u32 cfg)
{
    void *collider = heap_alloc(PHYS_SPHERE_COLLIDER_SIZE, 2, 0x40);
    if (collider != NULL) {
        if (phys_sphere_collider_init(collider, cfg) != 0) {
            return collider;
        }
        if (collider != NULL) {
            heap_free(collider);
        }
    }
    return NULL;
}
