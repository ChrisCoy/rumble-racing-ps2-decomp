/* @orig func_00150820 0x00150820 */
#include "ps2types.h"

typedef struct Vector4 {
    f32 x;
    f32 y;
    f32 z;
    f32 w;
} Vector4;

typedef struct PhysicsData {
    u8 pad0[0x60];
    Vector4 linearVel;      /* 0x60 */
    u8 pad1[0x10];
    Vector4 angularVel;     /* 0x80 */
    u8 pad2[0xb4];
    u32 flags;              /* 0x144 */
    u8 pad3[0x1c];
    f32 mass;               /* 0x164 */
} PhysicsData;

typedef struct BodyData {
    u8 pad0[0x1a0];
    u32 flags;              /* 0x1a0 */
    f32 normalImpulse;      /* 0x1a4 */
    u8 pad1[0x8];
    f32 elasticity;         /* 0x1b0 */
    f32 frictionCoeff;      /* 0x1b4 */
} BodyData;

typedef struct Vehicle {
    u8 pad0[0xc];
    PhysicsData *physics;   /* 0x0c */
    BodyData *body;         /* 0x10 */
} Vehicle;

extern void phys_body_add_force_at_offset(PhysicsData *physics, Vector4 *impulse, Vector4 *contactPoint);

/*
 * Resolves collision impulse and friction between two vehicles given contact points and normals.
 */
void phys_resolve_body_pair_impulse(f32 restitution, Vehicle *vehA, Vector4 *contactA, Vector4 *normalA,
                   Vehicle *vehB, Vector4 *contactB, Vector4 *normalB)
{
    Vector4 velA;
    Vector4 velB;
    Vector4 relVel;
    Vector4 negRelVel;
    f32 avgElasticity;
    f32 massA;
    f32 massB;
    f32 totalMass;
    f32 normalDot;

    avgElasticity = (vehA->body->elasticity + vehB->body->elasticity) * 0.5f;

    /* velA = linearVelA + cross(angularVelA, contactA) */
    velA.x = vehA->physics->linearVel.x + (vehA->physics->angularVel.y * contactA->z - vehA->physics->angularVel.z * contactA->y);
    velA.y = vehA->physics->linearVel.y + (vehA->physics->angularVel.z * contactA->x - vehA->physics->angularVel.x * contactA->z);
    velA.z = vehA->physics->linearVel.z + (vehA->physics->angularVel.x * contactA->y - vehA->physics->angularVel.y * contactA->x);
    velA.w = vehA->physics->linearVel.w;

    /* velB = linearVelB + cross(angularVelB, contactB) */
    velB.x = vehB->physics->linearVel.x + (vehB->physics->angularVel.y * contactB->z - vehB->physics->angularVel.z * contactB->y);
    velB.y = vehB->physics->linearVel.y + (vehB->physics->angularVel.z * contactB->x - vehB->physics->angularVel.x * contactB->z);
    velB.z = vehB->physics->linearVel.z + (vehB->physics->angularVel.x * contactB->y - vehB->physics->angularVel.y * contactB->x);
    velB.w = vehB->physics->linearVel.w;

    relVel.x = velA.x - velB.x;
    relVel.y = velA.y - velB.y;
    relVel.z = velA.z - velB.z;
    relVel.w = velA.w - velB.w;

    negRelVel.x = -relVel.x;
    negRelVel.y = -relVel.y;
    negRelVel.z = -relVel.z;
    negRelVel.w = relVel.w;

    massA = vehA->physics->mass;
    massB = vehB->physics->mass;
    totalMass = massA + massB;

    /* Process collision response on Vehicle A */
    normalDot = relVel.x * normalB->x + relVel.y * normalB->y + relVel.z * normalB->z + relVel.w * normalB->w;
    if (normalDot < 0.0f) {
        f32 lenSqContactA;
        f32 invLenContactA;
        Vector4 normContactA;
        f32 lenSqNegRelVel;
        f32 invLenNegRelVel;
        Vector4 normNegRelVel;
        f32 cosAngle;
        Vector4 normalImpulse;
        f32 impulseScale;
        Vector4 totalImpulseA;
        Vector4 tangentVelA;
        f32 tangentSpeed;

        vehA->body->normalImpulse = -normalDot;

        lenSqContactA = contactA->x * contactA->x + contactA->y * contactA->y + contactA->z * contactA->z + contactA->w * contactA->w;
        invLenContactA = ps2_rsqrt_div_rz(1.0f, lenSqContactA);
        normContactA.x = contactA->x * invLenContactA;
        normContactA.y = contactA->y * invLenContactA;
        normContactA.z = contactA->z * invLenContactA;

        lenSqNegRelVel = negRelVel.x * negRelVel.x + negRelVel.y * negRelVel.y + negRelVel.z * negRelVel.z + negRelVel.w * negRelVel.w;
        invLenNegRelVel = ps2_rsqrt_div_rz(1.0f, lenSqNegRelVel);
        normNegRelVel.x = negRelVel.x * invLenNegRelVel;
        normNegRelVel.y = negRelVel.y * invLenNegRelVel;
        normNegRelVel.z = negRelVel.z * invLenNegRelVel;

        cosAngle = __builtin_fabsf(normNegRelVel.x * normContactA.x + normNegRelVel.y * normContactA.y + normNegRelVel.z * normContactA.z);

        normalImpulse.x = normalB->x * normalDot;
        normalImpulse.y = normalB->y * normalDot;
        normalImpulse.z = normalB->z * normalDot;
        normalImpulse.w = normalB->w * normalDot;

        impulseScale = ((-avgElasticity * (0.25f + 0.75f * (cosAngle * cosAngle))) * (massB * massA)) / (restitution * totalMass);
        totalImpulseA.x = normalImpulse.x * impulseScale;
        totalImpulseA.y = normalImpulse.y * impulseScale;
        totalImpulseA.z = normalImpulse.z * impulseScale;
        totalImpulseA.w = normalImpulse.w * impulseScale;

        tangentVelA.x = relVel.x - normalImpulse.x;
        tangentVelA.y = relVel.y - normalImpulse.y;
        tangentVelA.z = relVel.z - normalImpulse.z;
        tangentVelA.w = relVel.w - normalImpulse.w;

        tangentSpeed = __builtin_sqrtf(tangentVelA.x * tangentVelA.x + tangentVelA.y * tangentVelA.y + tangentVelA.z * tangentVelA.z + tangentVelA.w * tangentVelA.w);
        if (tangentSpeed > 1e-6f) {
            f32 invSpeed = 1.0f / tangentSpeed;
            tangentVelA.x *= invSpeed;
            tangentVelA.y *= invSpeed;
            tangentVelA.z *= invSpeed;
            tangentVelA.w *= invSpeed;
        }

        if (tangentSpeed > 0.0001f) {
            f32 impulseLen = __builtin_sqrtf(totalImpulseA.x * totalImpulseA.x + totalImpulseA.y * totalImpulseA.y + totalImpulseA.z * totalImpulseA.z + totalImpulseA.w * totalImpulseA.w);
            f32 frictionLimit = -vehA->body->frictionCoeff * impulseLen;
            f32 maxFriction = -(massA * 5.0f);
            if (maxFriction <= frictionLimit) {
                maxFriction = frictionLimit;
            }
            totalImpulseA.x += tangentVelA.x * maxFriction;
            totalImpulseA.y += tangentVelA.y * maxFriction;
            totalImpulseA.z += tangentVelA.z * maxFriction;
            totalImpulseA.w += tangentVelA.w * maxFriction;
        }

        if ((vehA->physics->flags & 1) == 0) {
            phys_body_add_force_at_offset(vehA->physics, &totalImpulseA, contactA);
            vehA->body->flags |= 0x800000;
        }
    }

    /* Process collision response on Vehicle B */
    normalDot = negRelVel.x * normalA->x + negRelVel.y * normalA->y + negRelVel.z * normalA->z + negRelVel.w * normalA->w;
    if (normalDot < 0.0f) {
        f32 lenSqContactB;
        f32 invLenContactB;
        Vector4 normContactB;
        f32 lenSqRelVel;
        f32 invLenRelVel;
        Vector4 normRelVel;
        f32 cosAngle;
        Vector4 normalImpulse;
        f32 impulseScale;
        Vector4 totalImpulseB;
        Vector4 tangentVelB;
        f32 tangentSpeed;

        vehB->body->normalImpulse = -normalDot;

        lenSqContactB = contactB->x * contactB->x + contactB->y * contactB->y + contactB->z * contactB->z + contactB->w * contactB->w;
        invLenContactB = ps2_rsqrt_div_rz(1.0f, lenSqContactB);
        normContactB.x = contactB->x * invLenContactB;
        normContactB.y = contactB->y * invLenContactB;
        normContactB.z = contactB->z * invLenContactB;

        lenSqRelVel = relVel.x * relVel.x + relVel.y * relVel.y + relVel.z * relVel.z + relVel.w * relVel.w;
        invLenRelVel = ps2_rsqrt_div_rz(1.0f, lenSqRelVel);
        normRelVel.x = relVel.x * invLenRelVel;
        normRelVel.y = relVel.y * invLenRelVel;
        normRelVel.z = relVel.z * invLenRelVel;

        cosAngle = __builtin_fabsf(normRelVel.x * normContactB.x + normRelVel.y * normContactB.y + normRelVel.z * normContactB.z);

        normalImpulse.x = normalA->x * normalDot;
        normalImpulse.y = normalA->y * normalDot;
        normalImpulse.z = normalA->z * normalDot;
        normalImpulse.w = normalA->w * normalDot;

        impulseScale = ((-avgElasticity * (0.25f + 0.75f * (cosAngle * cosAngle))) * (massB * massA)) / (restitution * totalMass);
        totalImpulseB.x = normalImpulse.x * impulseScale;
        totalImpulseB.y = normalImpulse.y * impulseScale;
        totalImpulseB.z = normalImpulse.z * impulseScale;
        totalImpulseB.w = normalImpulse.w * impulseScale;

        tangentVelB.x = negRelVel.x - normalImpulse.x;
        tangentVelB.y = negRelVel.y - normalImpulse.y;
        tangentVelB.z = negRelVel.z - normalImpulse.z;
        tangentVelB.w = negRelVel.w - normalImpulse.w;

        tangentSpeed = __builtin_sqrtf(tangentVelB.x * tangentVelB.x + tangentVelB.y * tangentVelB.y + tangentVelB.z * tangentVelB.z + tangentVelB.w * tangentVelB.w);
        if (tangentSpeed > 1e-6f) {
            f32 invSpeed = 1.0f / tangentSpeed;
            tangentVelB.x *= invSpeed;
            tangentVelB.y *= invSpeed;
            tangentVelB.z *= invSpeed;
            tangentVelB.w *= invSpeed;
        }

        if (tangentSpeed > 0.0001f) {
            f32 impulseLen = __builtin_sqrtf(totalImpulseB.x * totalImpulseB.x + totalImpulseB.y * totalImpulseB.y + totalImpulseB.z * totalImpulseB.z + totalImpulseB.w * totalImpulseB.w);
            f32 frictionLimit = -vehB->body->frictionCoeff * impulseLen;
            f32 maxFriction = -(massB * 5.0f);
            if (maxFriction <= frictionLimit) {
                maxFriction = frictionLimit;
            }
            totalImpulseB.x += tangentVelB.x * maxFriction;
            totalImpulseB.y += tangentVelB.y * maxFriction;
            totalImpulseB.z += tangentVelB.z * maxFriction;
            totalImpulseB.w += tangentVelB.w * maxFriction;
        }

        if ((vehB->physics->flags & 1) == 0) {
            phys_body_add_force_at_offset(vehB->physics, &totalImpulseB, contactB);
            vehB->body->flags |= 0x800000;
        }
    }
}
