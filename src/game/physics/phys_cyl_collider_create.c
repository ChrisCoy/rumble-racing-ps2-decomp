/* @orig func_0014D640 0x0014D640 */
#include "ps2types.h"

extern void *heap_alloc(u32 size, u32 type, u32 align); /* func_00120E60 */
extern void heap_free(void *ptr); /* func_00121230 */
extern s32 phys_cyl_collider_init(u8 *collider, u8 *desc); /* func_0014D5D0 */

/**
 * Allocates a 0x1F0-byte type-1 cylinder/disc collider (heap 2, 64-byte aligned)
 * and initializes it via phys_cyl_collider_init. Frees and returns NULL on failure.
 *
 * @orig func_0014D640
 */
void *phys_cyl_collider_create(u8 *desc)
{
    void *collider;
    collider = heap_alloc(0x1f0, 2, 0x40);
    if (collider != NULL) {
        if (phys_cyl_collider_init((u8 *)collider, desc) == 0) {
            if (collider != NULL) {
                heap_free(collider);
            }
            return NULL;
        }
    }
    return collider;
}
