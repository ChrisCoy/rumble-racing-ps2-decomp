/* @orig func_0014CC40 0x0014CC40 */
#include "ps2types.h"

typedef struct Vector4 {
    f32 x;
    f32 y;
    f32 z;
    f32 w;
} Vector4;

typedef struct ColliderObj {
    u8 pad0[0x1c];
    u32 flags;
} ColliderObj;

typedef struct SurfaceData {
    void (*on_collision)(f32 dt, void *obj, struct SurfaceData *surface, void *body); /* 0x00 */
    void (*on_contact)(struct SurfaceData *surface, Vector4 *contact_pos);             /* 0x04 */
    u8 pad08[0x128];
    Vector4 rest_pos;                                                                  /* 0x130 */
    u8 pad140[0x60];
    u32 flags_1a0;                                                                     /* 0x1a0 */
    u8 pad1a4[4];
    f32 penetration_offset;                                                            /* 0x1a8 */
    u8 pad1ac[12];
    f32 restitution;                                                                   /* 0x1b8 */
    u8 pad1bc[4];
    f32 friction;                                                                      /* 0x1c0 */
} SurfaceData;

typedef struct PhysicsBody {
    Vector4 unk_00;          /* 0x00 */
    Vector4 unk_10;          /* 0x10 */
    Vector4 unk_20;          /* 0x20 */
    Vector4 unk_30;          /* 0x30 */
    Vector4 unk_40;          /* 0x40 */
    Vector4 unk_50;          /* 0x50 */
    Vector4 velocity;        /* 0x60 */
    Vector4 local_vel;       /* 0x70 */
    Vector4 ang_vel;         /* 0x80 */
    Vector4 local_ang;       /* 0x90 */
    f32     mat[12];         /* 0xa0..0xcf */
    Vector4 position;        /* 0xd0 */
    u8 padE0[0x60];
    void (*update_step)(f32 dt, struct PhysicsBody *body); /* 0x140 */
    u32 state_flags;         /* 0x144 */
    u8 pad148[8];
    u32 unk_150;             /* 0x150 */
    f32 speed;               /* 0x154 */
    u8 pad158[0x14];
    u32 unk_16c;             /* 0x16c */
} PhysicsBody;

extern s32  track_grid_clip_outcode(Vector4 *pos); /* func_001630A0 */
extern void track_query_wall_segment(Vector4 *pos, Vector4 *surface_pos, Vector4 *out_normal, Vector4 *out_contact, Vector4 *out_tangent, s32 *out_hit); /* func_001532C0 */
extern void phys_body_integrate(f32 dt, PhysicsBody *body); /* func_00148760 */
extern void phys_collider_query_ground(SurfaceData *surface, Vector4 *pos); /* func_0014CFF0 */

void phys_collider_step(ColliderObj *collider, SurfaceData *surface, PhysicsBody *body) {
    Vector4 contact_normal;
    Vector4 contact_point;
    Vector4 hit_vec;
    s32 hit_result;
    Vector4 delta;
    f32 dist;
    f32 normal_dot_vel;
    Vector4 normal_comp;
    Vector4 tangent_comp;
    const f32 fixed_dt = 0.016659999266266823f;

    if (collider != (ColliderObj *)0) {
        collider->flags |= 0x40000;
    }

    if (track_grid_clip_outcode(&body->position) == 0) {
        track_query_wall_segment(&body->position, &surface->rest_pos, &contact_normal, &contact_point, &hit_vec, &hit_result);

        if (hit_result >= 0) {
            delta.x = contact_point.x - body->position.x;
            delta.y = contact_point.y - body->position.y;
            delta.z = contact_point.z - body->position.z;

            dist = (delta.x * contact_normal.x) + (delta.y * contact_normal.y) + (delta.z * contact_normal.z);
            if (dist < 0.0f) {
                dist -= surface->penetration_offset;
            } else {
                dist += surface->penetration_offset;
            }

            body->position.x += contact_normal.x * dist;
            body->position.y += contact_normal.y * dist;
            body->position.z += contact_normal.z * dist;

            if (surface->on_contact != (void *)0) {
                surface->on_contact(surface, &body->position);
            }

            normal_dot_vel = (body->velocity.x * contact_normal.x) +
                             (body->velocity.y * contact_normal.y) +
                             (body->velocity.z * contact_normal.z);

            normal_comp.x = contact_normal.x * normal_dot_vel;
            normal_comp.y = contact_normal.y * normal_dot_vel;
            normal_comp.z = contact_normal.z * normal_dot_vel;

            tangent_comp.x = body->velocity.x - normal_comp.x;
            tangent_comp.y = body->velocity.y - normal_comp.y;
            tangent_comp.z = body->velocity.z - normal_comp.z;

            body->velocity.x = (normal_comp.x * -surface->restitution) + (tangent_comp.x * surface->friction);
            body->velocity.y = (normal_comp.y * -surface->restitution) + (tangent_comp.y * surface->friction);
            body->velocity.z = (normal_comp.z * -surface->restitution) + (tangent_comp.z * surface->friction);

            /* vcallms 0x160: local_vel = M^T * velocity */
            body->local_vel.x = body->mat[0] * body->velocity.x + body->mat[1] * body->velocity.y + body->mat[2]  * body->velocity.z;
            body->local_vel.y = body->mat[4] * body->velocity.x + body->mat[5] * body->velocity.y + body->mat[6]  * body->velocity.z;
            body->local_vel.z = body->mat[8] * body->velocity.x + body->mat[9] * body->velocity.y + body->mat[10] * body->velocity.z;
            body->local_vel.w = body->velocity.w; /* vcallms 0x160 passes v.w through */

            body->speed = ps2_sqrtf((body->velocity.x * body->velocity.x) +
                                    (body->velocity.y * body->velocity.y) +
                                    (body->velocity.z * body->velocity.z));
        }

        surface->on_collision(0.0f, collider, surface, body);
        body->update_step(fixed_dt, body);
        phys_body_integrate(fixed_dt, body);
        phys_collider_query_ground(surface, &body->position);

        if ((surface->flags_1a0 & 0x08000000) != 0) {
            body->velocity.x *= -0.5f;
            body->velocity.y *= 0.5f;
            body->velocity.z *= -0.5f;
            body->position = surface->rest_pos;
            phys_collider_query_ground(surface, &body->position);
        }
    } else {
        body->position = surface->rest_pos;
        body->unk_00 = (Vector4){0.0f, 0.0f, 0.0f, 0.0f};
        body->unk_20 = body->unk_10;
        body->unk_10 = (Vector4){0.0f, 0.0f, 0.0f, 0.0f};
        body->unk_40 = (Vector4){0.0f, 0.0f, 0.0f, 0.0f};

        if ((body->state_flags & 0x80000000) != 0) {
            body->unk_30 = (Vector4){0.0f, 0.0f, 0.0f, 0.0f};
            body->state_flags &= 0x7fffffff;
        }

        body->unk_50 = (Vector4){0.0f, 0.0f, 0.0f, 0.0f};
        body->unk_30 = (Vector4){0.0f, 0.0f, 0.0f, 0.0f};
        body->ang_vel = (Vector4){0.0f, 0.0f, 0.0f, 0.0f};
        body->local_ang = (Vector4){0.0f, 0.0f, 0.0f, 0.0f};
        body->velocity = (Vector4){0.0f, 0.0f, 0.0f, 0.0f};
        body->local_vel = (Vector4){0.0f, 0.0f, 0.0f, 0.0f};

        body->unk_150 = 0;
        body->speed = 0.0f;
        body->unk_16c = 0;
    }
}
