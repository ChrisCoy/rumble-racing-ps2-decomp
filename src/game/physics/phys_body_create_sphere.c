#include "ps2types.h"
#include "game/physics.h"

extern void *heap_alloc(u32 size, u32 align, u32 flag);            /* func_00120E60 */
extern void heap_free(void *ptr);                                  /* func_00121230 */
extern s32 phys_body_init_sphere(PhysBody *body, PhysBodyConfig *cfg); /* func_00148EE0 */

/* Allocates and initializes a 0x180-byte solid-sphere PhysBody; returns NULL on failure. */
void *phys_body_create_sphere(PhysBodyConfig *cfg)
{
    PhysBody *body = (PhysBody *)heap_alloc(PHYS_BODY_SIZE, 2, 0x40);
    if (body != NULL) {
        if (phys_body_init_sphere(body, cfg) != 0) {
            return body;
        }
        if (body != NULL) {
            heap_free(body);
        }
    }
    return NULL;
}
