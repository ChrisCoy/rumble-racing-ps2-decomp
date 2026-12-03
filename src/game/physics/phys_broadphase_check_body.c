#include "ps2types.h"

extern void phys_pairs_push(void *body_a, void *body_b);

struct PhysTransform {
    u8 pad0[0xd0];
    f32 pos[4];
};

struct PhysShape {
    u8 pad0[0x1a8];
    f32 radius;
};

struct PhysBodyNode {
    struct PhysBodyNode *next;
    u8 pad4[8];
    struct PhysTransform *xform; /* 0x0c */
    struct PhysShape *shape;     /* 0x10 */
};

struct PhysWorldList {
    u8 pad0[0x10];
    struct PhysBodyNode *head;   /* 0x10 */
};

/*
 * phys_broadphase_check_body (@orig func_0014AE90)
 *
 * Tests `target` against every rigid body in `world->head` using bounding
 * spheres (radius at shape+0x1A8, position at xform+0xD0), invoking
 * func_00152D30 on each overlapping pair.
 */
void phys_broadphase_check_body(struct PhysWorldList *world, struct PhysBodyNode *target)
{
    struct PhysBodyNode *curr;

    for (curr = world->head; curr != NULL; curr = curr->next) {
        f32 dx = curr->xform->pos[0] - target->xform->pos[0];
        f32 dy = curr->xform->pos[1] - target->xform->pos[1];
        f32 dz = curr->xform->pos[2] - target->xform->pos[2];
        f32 dw = curr->xform->pos[3] - target->xform->pos[3];
        f32 dist = __builtin_sqrtf(dx * dx + dy * dy + dz * dz + dw * dw);
        f32 r_sum = curr->shape->radius + target->shape->radius;

        if (dist < r_sum) {
            phys_pairs_push(curr, target);
        }
    }
}
