#include "ps2types.h"
#include "game/physics.h"

/* Applies linear viscous drag: body->force += -drag * body->velocity. */
void phys_body_add_drag(f32 drag, f32 *body_f)
{
    f32 neg_drag = -drag;
    const f32 *vel = body_f + (__builtin_offsetof(PhysBody, velocity) / 4);

    body_f[0] = (vel[0] * neg_drag) + body_f[0];
    body_f[1] = (vel[1] * neg_drag) + body_f[1];
    body_f[2] = (vel[2] * neg_drag) + body_f[2];
    body_f[3] = (vel[3] * neg_drag) + body_f[3];
}
