/* @orig func_0014D130 0x0014D130 */
#include "ps2types.h"

/*
 * Collision / geometry test against a bounding sphere or capsule.
 * Computes offsets, invokes func_001532C0 to query potential intersection lines,
 * and if an intersection / proximity is found, calculates distance to the line segment
 * and updates the object's collision response parameters.
 */

typedef struct Vec4 {
    f32 x;
    f32 y;
    f32 z;
    f32 w;
} Vec4;

typedef struct ObjectCollisionState {
    u8 pad0[0x80];
    Vec4 normal;       /* 0x80 */
    Vec4 impactPoint;   /* 0x90 */
    s16 hitCount;      /* 0xa0 */
    u8 unk_a2;         /* 0xa2 */
    u8 surfaceType;    /* 0xa3 */
    f32 penetration;   /* 0xa4 */
    u32 unk_a8;        /* 0xa8 */
    u32 unk_ac;        /* 0xac */
    u8 padB0[0xf8];    /* 0xb0..0x1a7 */
    f32 radius;        /* 0x1a8 */
} ObjectCollisionState;

extern void track_query_wall_segment(Vec4 *p0, Vec4 *p1, Vec4 *outNormal, Vec4 *outP0, Vec4 *outP1, s32 *outStatus);

void phys_cyl_test_walls(ObjectCollisionState *obj, Vec4 *origin) {
    Vec4 localOffsets[4];
    Vec4 worldPts[4];
    Vec4 normal;
    Vec4 p0;
    Vec4 p1;
    s32 status;
    s32 i, j;
    f32 r = obj->radius;

    obj->hitCount = 0;
    obj->unk_a2 = 0;
    obj->penetration = 0.0f;
    obj->unk_ac = 0;
    obj->normal = (Vec4){ 0.0f, 0.0f, 0.0f, 0.0f };
    obj->impactPoint = (Vec4){ 0.0f, 0.0f, 0.0f, 0.0f };

    localOffsets[0].x = r;
    localOffsets[0].y = 0.0f;
    localOffsets[0].z = r;
    localOffsets[0].w = 0.0f;

    localOffsets[1].x = -r;
    localOffsets[1].y = 0.0f;
    localOffsets[1].z = -r;
    localOffsets[1].w = 0.0f;

    localOffsets[2].x = -r;
    localOffsets[2].y = 0.0f;
    localOffsets[2].z = r;
    localOffsets[2].w = 0.0f;

    localOffsets[3].x = r;
    localOffsets[3].y = 0.0f;
    localOffsets[3].z = -r;
    localOffsets[3].w = 0.0f;

    for (i = 0; i < 4; i++) {
        worldPts[i].x = localOffsets[i].x + origin->x;
        worldPts[i].y = localOffsets[i].y + origin->y;
        worldPts[i].z = localOffsets[i].z + origin->z;
        worldPts[i].w = localOffsets[i].w + origin->w;
    }

    for (i = 0; i < 2; i++) {
        track_query_wall_segment(&worldPts[i * 2], &worldPts[i * 2 + 1], &normal, &p0, &p1, &status);
        if (status < 0) {
            continue;
        }

        obj->surfaceType = (u8)status;

        for (j = 0; j < 2; j++) {
            Vec4 *offset = &localOffsets[i * 2 + j];
            f32 dot = offset->x * normal.x + offset->y * normal.y + offset->z * normal.z;

            if (dot < 0.0f) {
                Vec4 dir;
                Vec4 rel;
                f32 dirLenSq;
                f32 invLen;
                f32 crossX, crossY, crossZ;
                f32 dist;

                p0.y = origin->y;
                p1.y = origin->y;

                dir.x = p0.x - p1.x;
                dir.y = p0.y - p1.y;
                dir.z = p0.z - p1.z;
                dir.w = p0.w - p1.w;

                rel.x = p0.x - origin->x;
                rel.y = p0.y - origin->y;
                rel.z = p0.z - origin->z;
                rel.w = p0.w - origin->w;

                dirLenSq = dir.x * dir.x + dir.y * dir.y + dir.z * dir.z;
                invLen = 1.0f / __builtin_sqrtf(dirLenSq);

                dir.x *= invLen;
                dir.y *= invLen;
                dir.z *= invLen;

                crossX = dir.y * rel.z - dir.z * rel.y;
                crossY = dir.z * rel.x - dir.x * rel.z;
                crossZ = dir.x * rel.y - dir.y * rel.x;

                dist = __builtin_sqrtf(crossX * crossX + crossY * crossY + crossZ * crossZ);

                if (dist < r) {
                    obj->penetration = r - dist;
                    obj->impactPoint = normal;
                    obj->normal.x = normal.x * -r;
                    obj->normal.y = normal.y * -r;
                    obj->normal.z = normal.z * -r;
                    obj->normal.w = normal.w * -r;
                    obj->hitCount++;
                }
            }
        }
    }
}
