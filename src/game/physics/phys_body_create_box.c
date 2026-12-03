#include "ps2types.h"
#include "game/physics.h"

extern void *heap_alloc(u32 size, u32 type, u32 alignment);            /* func_00120E60 */
extern s32 phys_body_init_box(PhysBody *body, PhysBodyConfig *cfg);    /* func_001495D0 */
extern void heap_free(void *ptr);                                      /* func_00121230 */

/* Allocates and initializes a 0x180-byte cuboid PhysBody; returns NULL on failure. */
void *phys_body_create_box(PhysBodyConfig *cfg)
{
    PhysBody *body;

    body = (PhysBody *)heap_alloc(PHYS_BODY_SIZE, 2, 0x40);
    if (body != NULL) {
        if (phys_body_init_box(body, cfg) == 0) {
            if (body != NULL) {
                heap_free(body);
            }
            body = NULL;
        }
    }
    return body;
}
