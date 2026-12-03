#include "ps2types.h"

/* Accumulates a linear force vector into a PhysBody's force (+0x00). */
void phys_body_add_force(f32 *body_force, const f32 *force)
{
    body_force[0] = force[0] + body_force[0];
    body_force[1] = force[1] + body_force[1];
    body_force[2] = force[2] + body_force[2];
    body_force[3] = force[3] + body_force[3];
}
