#include "ps2types.h"
#include "game/physics.h"

extern s32 phys_body_init(PhysBody *body, const PhysBodyConfig *cfg); /* func_00148380 */
extern void phys_body_step_cylinder(void *body, f32 dt);              /* func_00149050 */

/*
 * Initializes a solid-cylinder PhysBody: computes principal moments of inertia
 * I_xx = I_zz = m*(h^2 + 4*r^2)/12, I_yy = m*r^2/2, their inverses and norm,
 * and installs phys_body_step_cylinder as step_fn. Returns 1 on success.
 */
s32 phys_body_init_cylinder(PhysBody *body, PhysBodyConfig *cfg)
{
    f32 height;
    f32 r;
    f32 mass;
    f32 inertia_diag;
    f32 inertia_y;
    f32 inv_diag;
    f32 inv_y;
    f32 inv_z;
    f32 ix, iy, iz;

    height = cfg->cyl_y1 - cfg->cyl_y0;
    if (height < 0.0f) {
        height = -height;
    }

    if (phys_body_init(body, cfg) != 0) {
        r = cfg->radius;
        mass = body->mass;

        /* I_xx = I_zz = mass * (height^2 + 4.0 * r^2) / 12.0 */
        inertia_diag = (mass * (height * height + (4.0f * r) * r)) / 12.0f;
        body->inertia_z = inertia_diag;
        body->inertia_x = inertia_diag;

        /* I_yy = (r * mass * r) / 2.0 */
        inertia_y = (r * (mass * r)) / 2.0f;
        body->inertia_y = inertia_y;

        inv_diag = 1.0f / body->inertia_x;
        body->inv_inertia_x = inv_diag;

        inv_y = 1.0f / body->inertia_y;
        body->inv_inertia_y = inv_y;

        inv_z = 1.0f / body->inertia_z;
        body->inv_inertia_z = inv_z;

        ix = body->inertia_x;
        iy = body->inertia_y;
        iz = body->inertia_z;

        body->inertia_norm = __builtin_sqrtf(ix * ix + iy * iy + iz * iz);
        body->step_fn = phys_body_step_cylinder;

        return 1;
    }

    return 0;
}
