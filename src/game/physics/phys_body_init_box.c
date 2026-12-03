#include "ps2types.h"
#include "game/physics.h"

extern s32 phys_body_init(PhysBody *body, const PhysBodyConfig *cfg); /* func_00148380 */
extern void phys_body_step_box(void *body, f32 dt);                   /* func_001493E0 */

/*
 * Initializes a rectangular cuboid PhysBody from AABB extents:
 * I_xx = m*(dy^2 + dz^2)/12, I_yy = m*(dx^2 + dz^2)/12, I_zz = m*(dy^2 + dx^2)/12,
 * and installs phys_body_step_box as step_fn. Returns 1 on success.
 */
s32 phys_body_init_box(PhysBody *body, PhysBodyConfig *cfg)
{
    PhysBoxBounds *b = cfg->bounds;
    f32 dx = __builtin_fabsf(b->max_x - b->min_x);
    f32 dy = __builtin_fabsf(b->max_y - b->min_y);
    f32 dz = __builtin_fabsf(b->max_z - b->min_z);

    s32 res = phys_body_init(body, cfg);
    if (res != 0) {
        f32 mass = body->mass;
        f32 c = 12.0f;
        f32 one = 1.0f;

        f32 i_x = mass * (dy * dy + dz * dz);
        f32 inv_ix = c / i_x;
        body->inv_inertia_x = inv_ix;

        f32 i_y = mass * (dx * dx + dz * dz);
        f32 inv_iy = c / i_y;
        body->inv_inertia_y = inv_iy;

        f32 i_z = mass * (dy * dy + dx * dx);
        f32 inv_iz = c / i_z;
        body->inv_inertia_z = inv_iz;

        f32 ix = one / body->inv_inertia_x;
        body->inertia_x = ix;

        f32 iy = one / body->inv_inertia_y;
        body->inertia_y = iy;

        f32 iz = one / body->inv_inertia_z;
        body->inertia_z = iz;

        f32 ix2 = body->inertia_x * body->inertia_x;
        f32 iy2 = body->inertia_y * body->inertia_y;
        f32 iz2 = body->inertia_z * body->inertia_z;

        body->inertia_norm = sqrtf(ix2 + iy2 + iz2);
        body->step_fn = phys_body_step_box;
        return 1;
    }

    return 0;
}
