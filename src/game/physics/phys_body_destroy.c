#include "ps2types.h"

extern void phys_collider_destroy(void *collider); /* func_0014C820 */
extern void heap_free(void *ptr);                  /* func_00121230 */

struct PhysVisualCb {
    u8 pad00[0x0c];
    void (*destroy_fn)(struct PhysVisualCb *self); /* 0x0c */
};

struct PhysBody {
    u8 pad00[0x0c];
    void *xform;                 /* 0x0c */
    void *collider;              /* 0x10 */
    struct PhysVisualCb *visual; /* 0x14 */
    u8 pad18[0x18];
    void *aux_data;              /* 0x30 */
};

/*
 * phys_body_destroy (@orig func_00147580)
 *
 * Tears down a rigid body: destroys its collider, frees transform/visual
 * (invoking visual->destroy_fn if present) and aux_data, then frees the body.
 */
void phys_body_destroy(struct PhysBody *body)
{
    phys_collider_destroy(body->collider);

    if (body->xform != NULL) {
        heap_free(body->xform);
    }

    if (body->visual != NULL) {
        if (body->visual->destroy_fn != NULL) {
            body->visual->destroy_fn(body->visual);
        }
        heap_free(body->visual);
    }

    if (body->aux_data != NULL) {
        heap_free(body->aux_data);
    }

    heap_free(body);
}
