/* @orig func_00152780 0x00152780 */
#include "ps2types.h"

struct TransformState {
    u8 pad_00[0x50];
    f32 vel[4];        /* 0x50 */
    u8 pad_60[0x40];
    f32 mat[4][4];     /* 0xa0 */
    u8 pad_e0[0x64];
    u32 flags;         /* 0x144 */
};

struct CollisionBody {
    u8 pad_00[0x10];
    f32 local_pos[4];  /* 0x10 */
    u8 pad_20[0x140];
    f32 world_pos[4];  /* 0x160 */
    u8 pad_170[0x38];
    f32 radius;        /* 0x1a8 */
};

struct CollisionObject {
    u8 pad_00[0x0c];
    struct TransformState* state; /* 0x0c */
    struct CollisionBody* body;   /* 0x10 */
};

s32 phys_collide_sphere_sphere(struct CollisionObject* objA, f32* outOffsetA, f32* outNormal, f32* outPenA,
                  struct CollisionObject* objB, f32* outOffsetB, f32* outNegNormal, f32* outPenB)
{
    f32 radiusB = objB->body->radius;
    f32 radiusA = objA->body->radius;
    f32 posA[4];
    f32 posB[4];
    f32 delta[4];
    f32 distSq, dist;
    s32 i;

    for (i = 0; i < 4; i++) {
        posA[i] = objA->state->mat[0][i] * objA->body->local_pos[0] +
                  objA->state->mat[1][i] * objA->body->local_pos[1] +
                  objA->state->mat[2][i] * objA->body->local_pos[2] +
                  objA->state->mat[3][i] * objA->body->local_pos[3];

        posB[i] = objB->state->mat[0][i] * objB->body->local_pos[0] +
                  objB->state->mat[1][i] * objB->body->local_pos[1] +
                  objB->state->mat[2][i] * objB->body->local_pos[2] +
                  objB->state->mat[3][i] * objB->body->local_pos[3];

        delta[i] = posB[i] - posA[i];
    }

    distSq = delta[0] * delta[0] + delta[1] * delta[1] +
             delta[2] * delta[2] + delta[3] * delta[3];
    dist = ps2_sqrtf(distSq);

    if (dist >= radiusA + radiusB) {
        return 0;
    }

    {
        f32 invDist = ps2_rsqrt_div_rz(1.0f, distSq);
        for (i = 0; i < 4; i++) {
            outNormal[i] = delta[i] * invDist;
            outOffsetA[i] = outNormal[i] * radiusA;
        }

        outNegNormal[0] = -outNormal[0];
        outNegNormal[1] = -outNormal[1];
        outNegNormal[2] = -outNormal[2];
        outNegNormal[3] =  outNormal[3];

        for (i = 0; i < 4; i++) {
            outOffsetB[i] = outNegNormal[i] * radiusB;
        }
    }

    for (i = 0; i < 3; i++) {
        objA->body->world_pos[i] = posA[i] + outOffsetA[i];
        objB->body->world_pos[i] = posB[i] + outOffsetB[i];
    }
    objA->body->world_pos[3] = 1.0f;
    objB->body->world_pos[3] = 1.0f;

    for (i = 0; i < 4; i++) {
        outPenA[i] = objB->body->world_pos[i] - objA->body->world_pos[i];
    }

    {
        u32 flagA = objA->state->flags & 1;
        u32 flagB = objB->state->flags & 1;

        if (flagA != 0 && flagB == 0) {
            outPenB[0] = -outPenA[0];
            outPenB[1] = -outPenA[1];
            outPenB[2] = -outPenA[2];
            outPenB[3] =  outPenA[3];

            outPenA[0] = 0.0f;
            outPenA[1] = 0.0f;
            outPenA[2] = 0.0f;
            outPenA[3] = 0.0f;
            return 1;
        }

        if (flagB != 0 && flagA == 0) {
            outPenB[0] = 0.0f;
            outPenB[1] = 0.0f;
            outPenB[2] = 0.0f;
            outPenB[3] = 0.0f;
            return 1;
        }

        {
            u64* velA64 = (u64*)objA->state->vel;
            u64* velB64 = (u64*)objB->state->vel;
            u32 hasVelA = ((velA64[0] | velA64[1]) != 0);
            u32 hasVelB = ((velB64[0] | velB64[1]) != 0);

            outPenA[0] *= 0.5f;
            outPenA[1] *= 0.5f;
            outPenA[2] *= 0.5f;
            outPenA[3] = 0.0f;

            outPenB[0] = -outPenA[0];
            outPenB[1] = -outPenA[1];
            outPenB[2] = -outPenA[2];
            outPenB[3] =  outPenA[3];

            if (hasVelA && !hasVelB) {
                f32 lenSq = outPenA[0] * outPenA[0] + outPenA[1] * outPenA[1] +
                            outPenA[2] * outPenA[2] + outPenA[3] * outPenA[3];
                f32 len = ps2_sqrtf(lenSq);
                f32 norm[4];

                if (len > 1.0e-6f) {
                    f32 invLen = ps2_rsqrt_div_rz(1.0f, lenSq);
                    norm[0] = outPenA[0] * invLen;
                    norm[1] = outPenA[1] * invLen;
                    norm[2] = outPenA[2] * invLen;
                    norm[3] = outPenA[3] * invLen;
                }

                if (len > 0.001f) {
                    f32 dot = objA->state->vel[0] * norm[0] +
                              objA->state->vel[1] * norm[1] +
                              objA->state->vel[2] * norm[2] +
                              objA->state->vel[3] * norm[3];

                    if (dot < 0.0f) {
                        f32 corr[4];
                        corr[0] = norm[0] * dot;
                        corr[1] = norm[1] * dot;
                        corr[2] = norm[2] * dot;
                        corr[3] = norm[3] * dot;

                        for (i = 0; i < 4; i++) {
                            outPenA[i] += corr[i];
                            outPenB[i] += corr[i];
                        }
                    }
                }
            } else if (!hasVelA && hasVelB) {
                f32 lenSq = outPenB[0] * outPenB[0] + outPenB[1] * outPenB[1] +
                            outPenB[2] * outPenB[2] + outPenB[3] * outPenB[3];
                f32 len = ps2_sqrtf(lenSq);
                f32 norm[4];

                if (len > 1.0e-6f) {
                    f32 invLen = ps2_rsqrt_div_rz(1.0f, lenSq);
                    norm[0] = outPenB[0] * invLen;
                    norm[1] = outPenB[1] * invLen;
                    norm[2] = outPenB[2] * invLen;
                    norm[3] = outPenB[3] * invLen;
                }

                if (len > 0.001f) {
                    f32 dot = objB->state->vel[0] * norm[0] +
                              objB->state->vel[1] * norm[1] +
                              objB->state->vel[2] * norm[2] +
                              objB->state->vel[3] * norm[3];

                    if (dot < 0.0f) {
                        f32 corr[4];
                        corr[0] = norm[0] * dot;
                        corr[1] = norm[1] * dot;
                        corr[2] = norm[2] * dot;
                        corr[3] = norm[3] * dot;

                        for (i = 0; i < 4; i++) {
                            outPenA[i] += corr[i];
                            outPenB[i] += corr[i];
                        }
                    }
                }
            } else {
                outPenA[0] /= 2.0f;
                outPenA[1] /= 2.0f;
                outPenA[2] /= 2.0f;
                outPenA[3] = 0.0f;

                outPenB[0] = -outPenA[0];
                outPenB[1] = -outPenA[1];
                outPenB[2] = -outPenA[2];
                outPenB[3] =  outPenA[3];
            }
        }
    }

    return 1;
}
