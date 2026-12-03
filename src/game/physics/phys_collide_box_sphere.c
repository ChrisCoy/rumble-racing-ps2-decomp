/* @orig func_00151E90 0x00151E90 */
#include "ps2types.h"

/*
 * Collision detection and response routine between two objects/vehicles.
 * Computes bounding box/sphere or SAT collision points, tests distance/separating axis,
 * calls func_00150EB0 for detailed check, and updates positions and impulse vectors.
 */

typedef struct Vector4 {
    f32 x;
    f32 y;
    f32 z;
    f32 w;
} __attribute__((aligned(16))) Vector4;   /* VU code (lqc2/sqc2) ignores the low 4 address bits */

typedef struct Matrix4x4 {
    Vector4 row[4];
} Matrix4x4;

typedef struct ObjectData {
    u8 pad0[0xc];
    struct ObjectSubA *subA; /* +0x0c */
    struct ObjectSubB *subB; /* +0x10 */
} ObjectData;

typedef struct ObjectSubA {
    u8 pad0[0x50];
    Vector4 vel;             /* +0x50 */
    u8 pad1[0x40];
    Matrix4x4 matrix;        /* +0xa0 */
    u8 pad2[0x64];
    u32 flags;               /* +0x144 */
} ObjectSubA;

typedef struct ObjectSubB {
    u8 pad0[0x10];
    Vector4 pos;             /* +0x10 */
    u8 pad1[0x30];
    Vector4 extents;         /* +0x50 */
    s32 axisIndex;           /* +0x60 */
    u8 pad2[0xec];
    Vector4 worldPos;        /* +0x150 */
    Vector4 transformedPos;  /* +0x160 */
    u8 pad3[0x38];
    f32 radius;              /* +0x1a8 */
} ObjectSubB;

extern s32 phys_ray_intersect_box(Vector4 *pos, Vector4 *outPoint, Vector4 *plane, Vector4 *inPoint, Vector4 *outNormal);

#define extentsPos (*(Vector4 *)&fr[4])
#define extentsNeg (*(Vector4 *)&fr[8])

u32 phys_collide_box_sphere(ObjectData *objA, Vector4 *outVecA, Vector4 *outVecB,
                  Vector4 *outVecC, ObjectData *objB, Vector4 *outVecD,
                  Vector4 *outVecE, Vector4 *outVecF)
{
    ObjectSubA *subA_A = objA->subA;
    ObjectSubB *subB_A = objA->subB;
    ObjectSubA *subA_B = objB->subA;
    ObjectSubB *subB_B = objB->subB;
    f32 radiusB = subB_B->radius;

    Vector4 transformedA;
    Vector4 transformedB;
    /* Mirror of the original frame sp+288..sp+351: 3 stale words, the spilled objA (sp+300), extentsPos (sp+304),
       extentsNeg (sp+320), testPoint (sp+336). extentsPos[axis] with axis outside 0..3 reads these neighbours. */
    f32 fr[16] __attribute__((aligned(16)));
    Vector4 candidateA;
    Vector4 candidateB;
    Vector4 diffs[2] __attribute__((aligned(16)));
    f32 distSq[2];
    Vector4 testPoint;
    Vector4 hitNormal;

    u8 *osp;
    u32 bestIdx = 0;
    u32 altIdx = 0;
    s32 axis;
    f32 minDist = 4096.0f;
    s32 i;

    /* frame_parity grows this frame to the original 496 bytes, so $sp here IS the original's $sp. Pick up the
       stale stack the original reads: diffs[1] (sp+400) when neither candidate beats minDist, and the words
       around extentsPos for out-of-range axis values. */
    osp = (__typeof__(osp))__builtin_stack_address();
    {
        s32 k;
        /* sp+400 lies above GCC's own 344-byte frame (in the parity padding), so it still holds the stale data.
           sp+288..351 does not (GCC saves registers there), so axis values < -1 or > 7 are not reproduced. */
        for (k = 0; k < 4; k++) {
            ((f32 *)&diffs[1])[k] = ((volatile f32 *)(osp + 400))[k];
            fr[k] = 0.0f;
            fr[12 + k] = 0.0f;
        }
        ((u32 *)fr)[3] = (u32)objA;
    }

    /* Transform subB_A->pos by subA_A->matrix */
    transformedA.x = subA_A->matrix.row[0].x * subB_A->pos.x + subA_A->matrix.row[1].x * subB_A->pos.y + subA_A->matrix.row[2].x * subB_A->pos.z + subA_A->matrix.row[3].x * subB_A->pos.w;
    transformedA.y = subA_A->matrix.row[0].y * subB_A->pos.x + subA_A->matrix.row[1].y * subB_A->pos.y + subA_A->matrix.row[2].y * subB_A->pos.z + subA_A->matrix.row[3].y * subB_A->pos.w;
    transformedA.z = subA_A->matrix.row[0].z * subB_A->pos.x + subA_A->matrix.row[1].z * subB_A->pos.y + subA_A->matrix.row[2].z * subB_A->pos.z + subA_A->matrix.row[3].z * subB_A->pos.w;
    transformedA.w = subA_A->matrix.row[0].w * subB_A->pos.x + subA_A->matrix.row[1].w * subB_A->pos.y + subA_A->matrix.row[2].w * subB_A->pos.z + subA_A->matrix.row[3].w * subB_A->pos.w;

    /* Transform subB_B->pos by subA_B->matrix */
    transformedB.x = subA_B->matrix.row[0].x * subB_B->pos.x + subA_B->matrix.row[1].x * subB_B->pos.y + subA_B->matrix.row[2].x * subB_B->pos.z + subA_B->matrix.row[3].x * subB_B->pos.w;
    transformedB.y = subA_B->matrix.row[0].y * subB_B->pos.x + subA_B->matrix.row[1].y * subB_B->pos.y + subA_B->matrix.row[2].y * subB_B->pos.z + subA_B->matrix.row[3].y * subB_B->pos.w;
    transformedB.z = subA_B->matrix.row[0].z * subB_B->pos.x + subA_B->matrix.row[1].z * subB_B->pos.y + subA_B->matrix.row[2].z * subB_B->pos.z + subA_B->matrix.row[3].z * subB_B->pos.w;
    transformedB.w = subA_B->matrix.row[0].w * subB_B->pos.x + subA_B->matrix.row[1].w * subB_B->pos.y + subA_B->matrix.row[2].w * subB_B->pos.z + subA_B->matrix.row[3].w * subB_B->pos.w;

    extentsPos = subB_A->extents;
    extentsNeg.x = -subB_A->extents.x;
    extentsNeg.y = -subB_A->extents.y;
    extentsNeg.z = -subB_A->extents.z;
    extentsNeg.w = -subB_A->extents.w;

    axis = subB_A->axisIndex;
    candidateA.x = transformedA.x + subA_A->matrix.row[axis].x * ((f32 *)&extentsPos)[axis];
    candidateA.y = transformedA.y + subA_A->matrix.row[axis].y * ((f32 *)&extentsPos)[axis];
    candidateA.z = transformedA.z + subA_A->matrix.row[axis].z * ((f32 *)&extentsPos)[axis];
    candidateA.w = transformedA.w + subA_A->matrix.row[axis].w * ((f32 *)&extentsPos)[axis];

    candidateB.x = transformedA.x + subA_A->matrix.row[axis].x * ((f32 *)&extentsNeg)[axis];
    candidateB.y = transformedA.y + subA_A->matrix.row[axis].y * ((f32 *)&extentsNeg)[axis];
    candidateB.z = transformedA.z + subA_A->matrix.row[axis].z * ((f32 *)&extentsNeg)[axis];
    candidateB.w = transformedA.w + subA_A->matrix.row[axis].w * ((f32 *)&extentsNeg)[axis];

    for (i = 0; i < 2; i++) {
        Vector4 *cand = (i == 0) ? &candidateA : &candidateB;
        diffs[altIdx].x = transformedB.x - cand->x;
        diffs[altIdx].y = transformedB.y - cand->y;
        diffs[altIdx].z = transformedB.z - cand->z;
        diffs[altIdx].w = transformedB.w - cand->w;

        distSq[i] = diffs[altIdx].x * diffs[altIdx].x +
                    diffs[altIdx].y * diffs[altIdx].y +
                    diffs[altIdx].z * diffs[altIdx].z +
                    diffs[altIdx].w * diffs[altIdx].w;

        if (distSq[i] < minDist) {
            minDist = distSq[i];
            bestIdx = i;
            altIdx ^= 1;
        }
    }

    altIdx ^= 1;

    {
        s32 ret;
        f32 diffVal = distSq[bestIdx ^ 1] - distSq[bestIdx];
        if (diffVal < 0.0f) {
            diffVal = -diffVal;
        }

        if (diffVal < 0.0039f) {
            diffs[altIdx].x = transformedB.x - transformedA.x;
            diffs[altIdx].y = transformedB.y - transformedA.y;
            diffs[altIdx].z = transformedB.z - transformedA.z;
            diffs[altIdx].w = transformedB.w - transformedA.w;

            /* Multiply diffs[altIdx] by subA_A->matrix transpose (vcallms 0x160) into testPoint */
            testPoint.x = subA_A->matrix.row[0].x * diffs[altIdx].x + subA_A->matrix.row[0].y * diffs[altIdx].y + subA_A->matrix.row[0].z * diffs[altIdx].z;
            testPoint.y = subA_A->matrix.row[1].x * diffs[altIdx].x + subA_A->matrix.row[1].y * diffs[altIdx].y + subA_A->matrix.row[1].z * diffs[altIdx].z;
            testPoint.z = subA_A->matrix.row[2].x * diffs[altIdx].x + subA_A->matrix.row[2].y * diffs[altIdx].y + subA_A->matrix.row[2].z * diffs[altIdx].z;
            testPoint.w = diffs[altIdx].w; /* vcallms 0x160 passes v.w through */

            ret = phys_ray_intersect_box(&subB_A->pos, &testPoint, (Vector4 *)(ps2_gp - 0x7ff0), &subB_A->worldPos, &hitNormal);
        } else {
            testPoint.x = subA_A->matrix.row[0].x * diffs[altIdx].x + subA_A->matrix.row[0].y * diffs[altIdx].y + subA_A->matrix.row[0].z * diffs[altIdx].z;
            testPoint.y = subA_A->matrix.row[1].x * diffs[altIdx].x + subA_A->matrix.row[1].y * diffs[altIdx].y + subA_A->matrix.row[1].z * diffs[altIdx].z;
            testPoint.z = subA_A->matrix.row[2].x * diffs[altIdx].x + subA_A->matrix.row[2].y * diffs[altIdx].y + subA_A->matrix.row[2].z * diffs[altIdx].z;
            testPoint.w = diffs[altIdx].w; /* vcallms 0x160 passes v.w through */

            ret = phys_ray_intersect_box(&subB_A->pos, &testPoint, (bestIdx == 0) ? &extentsPos : &extentsNeg, &subB_A->worldPos, &hitNormal);
        }

        if ((ret & 0xff) == 0) {
            return 0;
        }
    }

    /* Transform subB_A->worldPos (3x3 direction) into outVecA */
    outVecA->x = subA_A->matrix.row[0].x * subB_A->worldPos.x + subA_A->matrix.row[1].x * subB_A->worldPos.y + subA_A->matrix.row[2].x * subB_A->worldPos.z;
    outVecA->y = subA_A->matrix.row[0].y * subB_A->worldPos.x + subA_A->matrix.row[1].y * subB_A->worldPos.y + subA_A->matrix.row[2].y * subB_A->worldPos.z;
    outVecA->z = subA_A->matrix.row[0].z * subB_A->worldPos.x + subA_A->matrix.row[1].z * subB_A->worldPos.y + subA_A->matrix.row[2].z * subB_A->worldPos.z;
    outVecA->w = 0.0f;

    /* Transform hitNormal (3x3 direction) into outVecB */
    outVecB->x = subA_A->matrix.row[0].x * hitNormal.x + subA_A->matrix.row[1].x * hitNormal.y + subA_A->matrix.row[2].x * hitNormal.z;
    outVecB->y = subA_A->matrix.row[0].y * hitNormal.x + subA_A->matrix.row[1].y * hitNormal.y + subA_A->matrix.row[2].y * hitNormal.z;
    outVecB->z = subA_A->matrix.row[0].z * hitNormal.x + subA_A->matrix.row[1].z * hitNormal.y + subA_A->matrix.row[2].z * hitNormal.z;
    outVecB->w = hitNormal.w; /* vmove.w */

    /* Normalize diffs[altIdx] into outVecE */
    {
        f32 lenSq = diffs[altIdx].x * diffs[altIdx].x +
                    diffs[altIdx].y * diffs[altIdx].y +
                    diffs[altIdx].z * diffs[altIdx].z +
                    diffs[altIdx].w * diffs[altIdx].w;
        f32 invLen = ps2_rsqrt_div_rz(1.0f, lenSq);

        outVecE->x = -(diffs[altIdx].x * invLen);
        outVecE->y = -(diffs[altIdx].y * invLen);
        outVecE->z = -(diffs[altIdx].z * invLen);
        outVecE->w = diffs[altIdx].w * invLen;
    }

    outVecD->x = outVecE->x * radiusB;
    outVecD->y = outVecE->y * radiusB;
    outVecD->z = outVecE->z * radiusB;
    outVecD->w = outVecE->w * radiusB;

    subB_A->transformedPos.x = outVecA->x + subA_A->matrix.row[3].x;
    subB_A->transformedPos.y = outVecA->y + subA_A->matrix.row[3].y;
    subB_A->transformedPos.z = outVecA->z + subA_A->matrix.row[3].z;
    subB_A->transformedPos.w = 1.0f;

    subB_B->transformedPos.x = outVecD->x + transformedB.x;
    subB_B->transformedPos.y = outVecD->y + transformedB.y;
    subB_B->transformedPos.z = outVecD->z + transformedB.z;
    subB_B->transformedPos.w = 1.0f;

    outVecC->x = subB_B->transformedPos.x - subB_A->transformedPos.x;
    outVecC->y = subB_B->transformedPos.y - subB_A->transformedPos.y;
    outVecC->z = subB_B->transformedPos.z - subB_A->transformedPos.z;
    outVecC->w = subB_B->transformedPos.w - subB_A->transformedPos.w;

    if (diffs[altIdx].x * outVecC->x + diffs[altIdx].y * outVecC->y + diffs[altIdx].z * outVecC->z < 0.0f) {
        if (((subA_A->flags & 1) != 0) && ((subA_B->flags & 1) == 0)) {
            outVecF->x = -outVecC->x;
            outVecF->y = -outVecC->y;
            outVecF->z = -outVecC->z;
            outVecF->w = outVecC->w;

            outVecC->x = 0.0f;
            outVecC->y = 0.0f;
            outVecC->z = 0.0f;
            outVecC->w = 0.0f;
        } else if (((subA_A->flags & 1) == 0) && ((subA_B->flags & 1) != 0)) {
            outVecF->x = 0.0f;
            outVecF->y = 0.0f;
            outVecF->z = 0.0f;
            outVecF->w = 0.0f;
        } else {
            u64 velA_raw = *(u64 *)&subA_A->vel;
            u64 velB_raw = *(u64 *)&subA_B->vel;
            u64 velA_hi = *(u64 *)((u8 *)&subA_A->vel + 8);
            u64 velB_hi = *(u64 *)((u8 *)&subA_B->vel + 8);
            u64 hasVelA = velA_raw | velA_hi;
            u64 hasVelB = velB_raw | velB_hi;

            outVecC->x *= 0.5f;
            outVecC->y *= 0.5f;
            outVecC->z *= 0.5f;
            outVecC->w = 0.0f;

            outVecF->x = -outVecC->x;
            outVecF->y = -outVecC->y;
            outVecF->z = -outVecC->z;
            outVecF->w = outVecC->w;

            if (hasVelA == 0 && hasVelB != 0) {
                f32 len = ps2_sqrtf(outVecF->x * outVecF->x + outVecF->y * outVecF->y +
                                          outVecF->z * outVecF->z + outVecF->w * outVecF->w);
                Vector4 norm = *outVecF;
                if (!(len <= 0.000001f)) {
                    f32 inv = 1.0f / len;
                    norm.x *= inv;
                    norm.y *= inv;
                    norm.z *= inv;
                    norm.w *= inv;
                }
                if (!(len <= 0.001f)) {
                    f32 dot = subA_B->vel.x * norm.x + subA_B->vel.y * norm.y +
                              subA_B->vel.z * norm.z + subA_B->vel.w * norm.w;
                    if (dot < 0.0f) {
                        Vector4 impulse;
                        impulse.x = norm.x * dot;
                        impulse.y = norm.y * dot;
                        impulse.z = norm.z * dot;
                        impulse.w = norm.w * dot;

                        outVecC->x += impulse.x;
                        outVecC->y += impulse.y;
                        outVecC->z += impulse.z;
                        outVecC->w += impulse.w;

                        outVecF->x += impulse.x;
                        outVecF->y += impulse.y;
                        outVecF->z += impulse.z;
                        outVecF->w += impulse.w;
                    }
                }
            } else if (hasVelA != 0 && hasVelB == 0) {
                f32 len = ps2_sqrtf(outVecC->x * outVecC->x + outVecC->y * outVecC->y +
                                          outVecC->z * outVecC->z + outVecC->w * outVecC->w);
                Vector4 norm = *outVecC;
                if (!(len <= 0.000001f)) {
                    f32 inv = 1.0f / len;
                    norm.x *= inv;
                    norm.y *= inv;
                    norm.z *= inv;
                    norm.w *= inv;
                }
                if (!(len <= 0.001f)) {
                    f32 dot = subA_A->vel.x * norm.x + subA_A->vel.y * norm.y +
                              subA_A->vel.z * norm.z + subA_A->vel.w * norm.w;
                    if (dot < 0.0f) {
                        Vector4 impulse;
                        impulse.x = norm.x * dot;
                        impulse.y = norm.y * dot;
                        impulse.z = norm.z * dot;
                        impulse.w = norm.w * dot;

                        outVecC->x += impulse.x;
                        outVecC->y += impulse.y;
                        outVecC->z += impulse.z;
                        outVecC->w += impulse.w;

                        outVecF->x += impulse.x;
                        outVecF->y += impulse.y;
                        outVecF->z += impulse.z;
                        outVecF->w += impulse.w;
                    }
                }
            }
        }
        return 1;
    }

    return 0;
}
