#include "ps2types.h"
#include "game/physics.h"

extern void *heap_alloc(u32 size, u32 align, u32 flags);                    /* func_00120E60 */
extern void heap_free(void *ptr);                                           /* func_00121230 */
extern s32 phys_body_init_cylinder(PhysBody *body, PhysBodyConfig *cfg);    /* func_00149230 */

/* Allocates and initializes a 0x180-byte solid-cylinder PhysBody; returns NULL on failure. */
void *phys_body_create_cylinder(PhysBodyConfig *cfg)
{
    PhysBody *body;

    body = (PhysBody *)heap_alloc(PHYS_BODY_SIZE, 2, 0x40);
    if (body != NULL) {
        if (phys_body_init_cylinder(body, cfg) == 0) {
            if (body != NULL) {
                heap_free(body);
            }
            body = NULL;
        }
    }
    return body;
}
