/* @orig func_00172A30 0x00172A30 */
#include "ps2types.h"

// Forward declaration of structures
typedef struct ListNode {
    struct ListNode *next;
    // other fields omitted / accessed via offsets
} ListNode;

typedef struct NodePool {
    u32 unk0;
    // pool header
} NodePool;

typedef struct Matrix4x4 {
    f32 m[4][4];
} Matrix4x4;

typedef struct Vector4 {
    f32 x, y, z, w;
} Vector4;

typedef struct ParticleItem {
    struct ParticleItem *next; // 0x00
    u8 pad04[0x0c];            // 0x04..0x0f
    f32 pos[3];                // 0x10, 0x14, 0x18
    f32 unk1c;                 // 0x1c
    f32 life;                  // 0x20
    f32 timer;                 // 0x24
    u8 stage;                  // 0x28
    u8 pad29[3];               // 0x29..0x2b
    f32 color[3];              // 0x2c, 0x30, 0x34
    u32 flags;                 // 0x38
    u8 pad3c[4];               // 0x3c
    f32 vel[3];                // 0x40, 0x44, 0x48
} ParticleItem;

typedef struct ParticleSystem {
    u32 unk00;                 // 0x00
    NodePool pool;             // 0x04
    ParticleItem *head;        // 0x08
    u8 pad0c[0x0c];            // 0x0c..0x17
    f32 rate;                  // 0x18
    f32 stageColor0[3];        // 0x1c, 0x20, 0x24
    f32 stageColor1[3];        // 0x28, 0x2c, 0x30
    f32 stageColor2[3];        // 0x34, 0x38, 0x3c
    f32 stageVel0[3];          // 0x40, 0x44, 0x48
    f32 stageVel1[3];          // 0x4c, 0x50, 0x54
    f32 stageVel2[3];          // 0x58, 0x5c, 0x60
    u8 pad64[4];               // 0x64
    u32 flags;                 // 0x68
    f32 spawnDist;             // 0x6c
    u8 pad70[4];               // 0x70
    f32 gravity;               // 0x74
    f32 drag;                  // 0x78
    u8 pad7c[0x14];            // 0x7c..0x8f
    Vector4 origin;            // 0x90
    Matrix4x4 *transform;      // 0xa0
} ParticleSystem;

// External function prototypes
extern void freelist_pool_release(NodePool *pool, ListNode *prev, ListNode *node);
extern ListNode *freelist_pool_alloc(NodePool *pool);
extern s32 fx_particle_step_vec3_clamp(ParticleItem *item, f32 vx, f32 vy, f32 vz, f32 cx, f32 cy, f32 cz);
extern void fx_particle_spawn_item(ParticleSystem *ps, ListNode *node, Vector4 *pos);

/*
 * func_00172A30:
 * Updates the active particles in a particle system over a given delta time (dt),
 * performing state transitions, physics integration (gravity & drag), node recycling,
 * and spawning new particles along the path if emission flags are active.
 */
void fx_particle_update_system(f32 dt, ParticleSystem *ps) {
    f32 scaledRate = ps->rate * dt;
    Vector4 worldPos __attribute__((aligned(16)));
    ParticleItem *curr;
    ParticleItem *prev = NULL;
    u32 prevStage = 3;
    s32 expiredAny = 0;

    if (ps->head == NULL && (ps->flags & 1) != 0) {
        ps->flags |= 0x10000000;
    }

    if (ps->transform == NULL) {
        worldPos = ps->origin;
    } else {
        if ((ps->flags & 0x10) != 0) {
            // Transform origin by matrix via COP2 / vector math
            f32 x = ps->origin.x;
            f32 y = ps->origin.y;
            f32 z = ps->origin.z;
            f32 w = ps->origin.w;
            worldPos.x = ps->transform->m[0][0] * x + ps->transform->m[1][0] * y + ps->transform->m[2][0] * z + ps->transform->m[3][0] * w;
            worldPos.y = ps->transform->m[0][1] * x + ps->transform->m[1][1] * y + ps->transform->m[2][1] * z + ps->transform->m[3][1] * w;
            worldPos.z = ps->transform->m[0][2] * x + ps->transform->m[1][2] * y + ps->transform->m[2][2] * z + ps->transform->m[3][2] * w;
            worldPos.w = ps->transform->m[0][3] * x + ps->transform->m[1][3] * y + ps->transform->m[2][3] * z + ps->transform->m[3][3] * w;
        } else {
            worldPos = ps->origin;
        }
    }

    curr = ps->head;
    while (curr != NULL) {
        ParticleItem *next = curr->next;

        if (curr->timer > 0.0f) {
            curr->timer -= 1.0f;
            if (curr->timer <= 0.0f) {
                curr->flags |= 1;
            }
        }

        if ((curr->flags & 1) != 0) {
            expiredAny = 1;
        }

        if (curr->stage < 3) {
            u32 stage = curr->stage;
            f32 *velBase = (f32 *)((u8 *)ps + stage * 4);
            f32 vx = velBase[16] * dt; // 0x40
            f32 vy = velBase[19] * dt; // 0x4c
            f32 vz = velBase[22] * dt; // 0x58
            s32 res;

            if (curr->stage == 2) {
                res = fx_particle_step_vec3_clamp( curr, vx, vy, vz, 0.0f, 0.0f, 0.0f);
            } else {
                f32 cx = *(f32 *)((u8 *)ps + stage * 4 + 0x20);
                f32 cy = *(f32 *)((u8 *)ps + stage * 4 + 0x2c);
                f32 cz = *(f32 *)((u8 *)ps + stage * 4 + 0x38);
                res = fx_particle_step_vec3_clamp( curr, vx, vy, vz, cx, cy, cz);
            }

            if (res == 0) {
                curr->stage++;
                if (curr->stage < 3) {
                    curr->color[0] = *(f32 *)((u8 *)ps + (u32)curr->stage * 4 + 0x1c);
                    curr->color[1] = *(f32 *)((u8 *)ps + (u32)curr->stage * 4 + 0x28);
                    curr->color[2] = *(f32 *)((u8 *)ps + (u32)curr->stage * 4 + 0x34);
                }
            }
        }

        curr->life += scaledRate;

        if ((ps->flags & 0x80000000) != 0) {
            if (ps->gravity != 0.0f) {
                curr->vel[1] += ps->gravity * dt;
            }
            if (ps->drag != 0.0f) {
                curr->vel[0] -= curr->vel[0] * ps->drag;
                curr->vel[1] -= curr->vel[1] * ps->drag;
                curr->vel[2] -= curr->vel[2] * ps->drag;
            }
            curr->pos[0] += curr->vel[0] * dt;
            curr->pos[1] += curr->vel[1] * dt;
            curr->pos[2] += curr->vel[2] * dt;
        }

        if (expiredAny || ((u32)curr->stage + (prevStage & 0xff) == 6)) {
            freelist_pool_release(&ps->pool, (ListNode *)prev, (ListNode *)curr);
            if (ps->head == NULL && (ps->flags & 1) != 0) {
                ps->flags |= 0x10000000;
                return;
            }
        } else {
            prev = curr;
        }

        prevStage = curr->stage;
        curr = next;
    }

    if ((ps->flags & 0x40) != 0) {
        return;
    }

    if (ps->head == NULL) {
        ListNode *newNode = freelist_pool_alloc(&ps->pool);
        if (newNode != NULL) {
            fx_particle_spawn_item(ps, newNode, &worldPos);
        }
    } else {
        Vector4 delta;
        Vector4 *headPos = (Vector4 *)((u8 *)ps->head + 0x10);
        delta.x = worldPos.x - headPos->x;
        delta.y = worldPos.y - headPos->y;
        delta.z = worldPos.z - headPos->z;
        delta.w = worldPos.w - headPos->w;

        f32 dist = (f32)__builtin_sqrtf(delta.x * delta.x + delta.y * delta.y + delta.z * delta.z + delta.w * delta.w);
        if (dist > 1e-06f) {
            f32 invDist = 1.0f / dist;
            delta.x *= invDist;
            delta.y *= invDist;
            delta.z *= invDist;
            delta.w *= invDist;
        }

        if ((ps->flags & 0x20000000) == 0 && dist >= ps->spawnDist) {
            Vector4 step;
            Vector4 curPos __attribute__((aligned(16)));
            step.x = delta.x * ps->spawnDist;
            step.y = delta.y * ps->spawnDist;
            step.z = delta.z * ps->spawnDist;
            step.w = delta.w * ps->spawnDist;

            curPos = *headPos;

            while (dist >= ps->spawnDist) {
                dist -= ps->spawnDist;
                ListNode *newNode = freelist_pool_alloc(&ps->pool);
                if (newNode != NULL) {
                    curPos.x += step.x;
                    curPos.y += step.y;
                    curPos.z += step.z;
                    curPos.w += step.w;
                    fx_particle_spawn_item(ps, newNode, &curPos);
                }
            }
        }
    }
}
