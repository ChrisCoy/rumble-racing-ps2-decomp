/* @orig func_0014A550 0x0014A550 */
#include "ps2types.h"

typedef struct {
    void *resource; /* 0x00 */
    u32 pad[3];
    u32 flags;      /* 0x10 */
} PhysOwnedResRef;

extern void heap_free(void *ptr); /* func_00121230 */

/**
 * Releases `ref->resource` via heap_free if bit 0 of `ref->flags` (owned) is set.
 *
 * @orig func_0014A550
 */
void phys_obj_free_owned_res(PhysOwnedResRef *ref)
{
    if (ref->flags & 1) {
        heap_free(ref->resource);
    }
}
