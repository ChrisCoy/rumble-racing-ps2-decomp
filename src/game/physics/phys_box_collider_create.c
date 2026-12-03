/* @orig func_0014FE00 0x0014FE00 */
#include "ps2types.h"

extern void *heap_alloc(u32 size, u32 type, u32 alignment);
extern s32 phys_box_collider_init(void *collider, u32 desc); /* func_0014FCF0 */
extern void heap_free(void *ptr);

/**
 * Allocates a 0x3E0-byte box collider (heap 2, 64-byte aligned) and initializes
 * it via phys_box_collider_init. Frees and returns NULL on failure.
 *
 * @orig func_0014FE00
 */
void *phys_box_collider_create(u32 desc)
{
    void *collider = heap_alloc(0x3e0, 2, 0x40);
    if (collider != NULL) {
        if (phys_box_collider_init(collider, desc) == 0) {
            if (collider != NULL) {
                heap_free(collider);
            }
            return NULL;
        }
        return collider;
    }
    return NULL;
}
