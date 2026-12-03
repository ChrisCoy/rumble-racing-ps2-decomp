#include "ps2types.h"
#include "game/physics.h"

extern s32 phys_body_init(PhysBody *body, PhysBodyConfig *cfg);   /* func_00148380 */
extern void phys_body_step_sphere(void *body, f32 dt);            /* func_00148D80 */

/*
 * Initializes a solid-sphere PhysBody: computes isotropic moment of inertia
 * I = (2/5) * m * r^2 (and 1/I), its norm, and installs phys_body_step_sphere.
 * Returns 1 on success, 0 on failure.
 */
s32 phys_body_init_sphere(PhysBody *body, PhysBodyConfig *cfg)
{
    if (phys_body_init(body, cfg) != 0) {
        f32 radius = cfg->radius;
        f32 inv_inertia = 5.0f / ((2.0f * body->mass) * (radius * radius));

        body->inv_inertia_x = inv_inertia;
        body->inv_inertia_z = inv_inertia;
        body->inv_inertia_y = inv_inertia;

        f32 inertia = 1.0f / body->inv_inertia_x;

        body->inertia_x = inertia;
        body->inertia_z = inertia;
        body->inertia_y = inertia;

        f32 ix = body->inertia_x;
        f32 iy = body->inertia_y;
        f32 iz = body->inertia_z;

        body->inertia_norm = __builtin_sqrtf((ix * ix) + (iy * iy) + (iz * iz));
        body->step_fn = phys_body_step_sphere;

        return 1;
    }

    return 0;
}
