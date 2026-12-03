/* @orig func_0014FEA0 0x0014FEA0 */
#include "ps2types.h"

// Forward declaration of unknown callee
extern void phys_body_add_force_scaled_torque(f32 param_1, void *param_2, void *param_3, void *param_4);

typedef struct Vec4 {
    f32 x;
    f32 y;
    f32 z;
    f32 w;
} Vec4;

typedef struct PhysData {
    u8 pad0[0x60];
    Vec4 linearVel;     // 0x60
    u8 pad70[0x10];
    Vec4 angularVel;    // 0x80
    u8 pad90[0x10];
    f32 unkA0;          // 0xa0
    f32 unkA4;          // 0xa4
    f32 unkA8;          // 0xa8
    f32 unkAC;          // 0xac
    u8 padB0[0x94];
    u32 flags144;       // 0x144
    u8 pad148[0x1c];
    f32 mass;           // 0x164
    u8 pad168[0xc];
    f32 unk174;         // 0x174
} PhysData;

typedef struct BodyData {
    u8 pad0[0x170];
    Vec4 unk170;        // 0x170
    Vec4 unk180;        // 0x180
    u8 pad190[0x10];
    u32 flags1a0;       // 0x1a0
    f32 unk1A4;         // 0x1a4
    u8 pad1A8[0x8];
    f32 unk1B0;         // 0x1b0
    f32 unk1B4;         // 0x1b4
    u8 pad1B8[0x20];
    f32 unk1D8;         // 0x1d8
    f32 unk1DC;         // 0x1dc
    f32 unk1E0;         // 0x1e0
} BodyData;

typedef struct Entity {
    u8 pad0[0xc];
    PhysData *phys;     // 0x0c
    BodyData *body;     // 0x10
    u8 pad14[0x8];
    u32 flags;          // 0x1c
} Entity;

#define sqrt_f ps2_sqrtf
#define abs_f __builtin_fabsf

/*
 * func_0014FEA0:
 * Resolves 3D vehicle/rigid-body collision dynamics and impulses between two entities.
 * Computes relative contact point velocities via linear velocity and angular cross-products,
 * determines normal/friction impulses scaled by mass and friction coefficients, updates
 * body contact state, and triggers secondary collision response callbacks.
 */
void phys_body_integrate_forces(f32 timeStep, Entity *objA, Vec4 *contactA, Vec4 *normalA,
                   Entity *objB, Vec4 *contactB, Vec4 *normalB) {
    Vec4 relVel;
    Vec4 vA, vB;
    f32 restitution;
    f32 massA, massB;
    f32 effMassA, effMassB;
    f32 normalVelA, normalVelB;
    f32 totalEffMass;
    f32 negRelX, negRelY, negRelZ;

    restitution = objA->body->unk1B0 + objB->body->unk1B0;

    // Contact velocity on objA: vA = linearVel + cross(angularVel, contactA)
    vA.x = objA->phys->linearVel.x + (objA->phys->angularVel.y * contactA->z - objA->phys->angularVel.z * contactA->y);
    vA.y = objA->phys->linearVel.y + (objA->phys->angularVel.z * contactA->x - objA->phys->angularVel.x * contactA->z);
    vA.z = objA->phys->linearVel.z + (objA->phys->angularVel.x * contactA->y - objA->phys->angularVel.y * contactA->x);
    vA.w = objA->phys->linearVel.w + 0.0f;   /* vadd.xyzw with the cross product's w = 0 */

    // Contact velocity on objB: vB = linearVel + cross(angularVel, contactB)
    vB.x = objB->phys->linearVel.x + (objB->phys->angularVel.y * contactB->z - objB->phys->angularVel.z * contactB->y);
    vB.y = objB->phys->linearVel.y + (objB->phys->angularVel.z * contactB->x - objB->phys->angularVel.x * contactB->z);
    vB.z = objB->phys->linearVel.z + (objB->phys->angularVel.x * contactB->y - objB->phys->angularVel.y * contactB->x);
    vB.w = objB->phys->linearVel.w + 0.0f;

    // Relative contact velocity
    relVel.x = vA.x - vB.x;
    relVel.y = vA.y - vB.y;
    relVel.z = vA.z - vB.z;
    relVel.w = vA.w - vB.w;

    negRelX = -relVel.x;
    negRelY = -relVel.y;
    negRelZ = -relVel.z;

    if (((objA->flags & 0x01000000) == 0) || ((objB->flags & 0x01000000) == 0)) {
        massA = objA->phys->mass;
        massB = objB->phys->mass;

        if ((objA->phys->flags144 & 1) == 0) {
            if ((objB->phys->flags144 & 1) != 0) {
                massA = massB * 3.0f;
            }
        } else {
            massB = massA * 3.0f;
        }

        if ((objA->flags & 0x00010000) == 0) {
            if ((objB->flags & 0x00010000) != 0) {
                objA->body->unk1E0 = 0.1f;
            }
        } else {
            objB->body->unk1E0 = 0.1f;
        }
    } else {
        massA = objA->phys->mass * objA->phys->unk174;
        massB = objB->phys->mass * objB->phys->unk174;
    }

    effMassA = massA;
    effMassB = massB;

    if (((objA->flags | objB->flags) & 0x00010000) != 0) {
        if (((objA->flags & 0x00010000) == 0) || ((objB->flags & 0x00010000) != 0)) {
            if ((objB->flags & 0x00010000) != 0) {
                if ((objA->flags & 0x00010000) == 0) {
                    effMassA = massB * 0.1f;
                    if (massA <= effMassA) {
                        effMassA = massA;
                    }
                }
            }
        } else {
            effMassB = massA * 0.1f;
            if (massB <= effMassB) {
                effMassB = massB;
            }
        }
    }

    totalEffMass = effMassA + effMassB;

    // --- Entity A Collision Response ---
    normalVelA = relVel.x * normalB->x + relVel.y * normalB->y + relVel.z * normalB->z;
    if (normalVelA < 0.0f) {
        Vec4 impulseNormal;
        Vec4 impulseTangent;
        Vec4 contactNormA;
        f32 contactLenA;
        f32 dotNormVel;
        f32 factorA;
        f32 tangLenA;
        f32 frictionLimitA;

        objA->body->unk1A4 = -normalVelA;

        /* vrsqrt on xyz (no threshold), w kept */
        contactLenA = ps2_rsqrt_div_rz(1.0f, (contactA->x * contactA->x + contactA->y * contactA->y) + contactA->z * contactA->z);
        contactNormA.x = contactA->x * contactLenA;
        contactNormA.y = contactA->y * contactLenA;
        contactNormA.z = contactA->z * contactLenA;
        contactNormA.w = contactA->w;

        objA->body->unk1D8 = sqrt_f(negRelX * negRelX + negRelY * negRelY + negRelZ * negRelZ);
        if (objA->body->unk1D8 > 1e-6f) {
            f32 invSpeed = 1.0f / objA->body->unk1D8;
            objA->body->unk170.x = negRelX * invSpeed;
            objA->body->unk170.y = negRelY * invSpeed;
            objA->body->unk170.z = negRelZ * invSpeed;
            objA->body->unk170.w = relVel.w;   /* vmove.w */
        }

        dotNormVel = abs_f(objA->body->unk170.x * contactNormA.x +
                           objA->body->unk170.y * contactNormA.y +
                           objA->body->unk170.z * contactNormA.z);

        Vec4 unscaledNormal;
        unscaledNormal.x = normalB->x * normalVelA;
        unscaledNormal.y = normalB->y * normalVelA;
        unscaledNormal.z = normalB->z * normalVelA;
        unscaledNormal.w = normalB->w * normalVelA;

        factorA = ((-restitution * (0.25f + 0.75f * (dotNormVel * dotNormVel))) * (effMassB * effMassA)) / (timeStep * totalEffMass);
        impulseNormal.x = unscaledNormal.x * factorA;
        impulseNormal.y = unscaledNormal.y * factorA;
        impulseNormal.z = unscaledNormal.z * factorA;
        impulseNormal.w = unscaledNormal.w * factorA;

        impulseTangent.x = relVel.x - unscaledNormal.x;
        impulseTangent.y = relVel.y - unscaledNormal.y;
        impulseTangent.z = relVel.z - unscaledNormal.z;
        impulseTangent.w = relVel.w - unscaledNormal.w;

        tangLenA = sqrt_f(impulseTangent.x * impulseTangent.x +
                          impulseTangent.y * impulseTangent.y +
                          impulseTangent.z * impulseTangent.z);

        if (tangLenA > 1e-6f) {
            f32 invTang = 1.0f / tangLenA;
            impulseTangent.x *= invTang;
            impulseTangent.y *= invTang;
            impulseTangent.z *= invTang;   /* w kept (vmove.w) */
        }

        if (tangLenA > 0.0001f) {
            f32 normMag = sqrt_f(impulseNormal.x * impulseNormal.x +
                                 impulseNormal.y * impulseNormal.y +
                                 impulseNormal.z * impulseNormal.z);
            f32 maxFriction = -objA->body->unk1B4 * normMag;
            frictionLimitA = -(effMassA * 5.0f);
            if (frictionLimitA <= maxFriction) {
                frictionLimitA = maxFriction;
            }

            /* vaddax ACC = impulse + 0 (drops -0), then vmaddx */
            impulseNormal.x = (impulseNormal.x + 0.0f) + impulseTangent.x * frictionLimitA;
            impulseNormal.y = (impulseNormal.y + 0.0f) + impulseTangent.y * frictionLimitA;
            impulseNormal.z = (impulseNormal.z + 0.0f) + impulseTangent.z * frictionLimitA;
            impulseNormal.w = (impulseNormal.w + 0.0f) + impulseTangent.w * frictionLimitA;
        }

        objA->body->unk1DC = ((objA->phys->unkA4 * objA->body->unk170.y +
                               objA->phys->unkA0 * objA->body->unk170.x) +
                              objA->phys->unkA8 * objA->body->unk170.z) +
                             objA->phys->unkAC * objA->body->unk170.w;

        if ((objA->phys->flags144 & 1) == 0) {
            if ((objA->body->flags1a0 & 0x20) != 0) {
                impulseNormal.y = 0.0f;
            }
            phys_body_add_force_scaled_torque(abs_f(objA->body->unk1DC) * 0.5f + 0.5f,
                          objA->phys, &impulseNormal, contactA);
        }

        objA->body->unk180 = impulseNormal;
        objA->body->flags1a0 |= 0x00800000;
    }

    // --- Entity B Collision Response ---
    normalVelB = negRelX * normalA->x + negRelY * normalA->y + negRelZ * normalA->z + relVel.w * normalA->w;
    if (normalVelB < 0.0f) {
        Vec4 impulseNormal;
        Vec4 impulseTangent;
        Vec4 contactNormB;
        f32 contactLenB;
        f32 dotNormVel;
        f32 factorB;
        f32 tangLenB;
        f32 frictionLimitB;

        objB->body->unk1A4 = -normalVelB;

        /* vrsqrt on xyz (no threshold), w kept */
        contactLenB = ps2_rsqrt_div_rz(1.0f, (contactB->x * contactB->x + contactB->y * contactB->y) + contactB->z * contactB->z);
        contactNormB.x = contactB->x * contactLenB;
        contactNormB.y = contactB->y * contactLenB;
        contactNormB.z = contactB->z * contactLenB;
        contactNormB.w = contactB->w;

        objB->body->unk1D8 = sqrt_f(relVel.x * relVel.x + relVel.y * relVel.y + relVel.z * relVel.z);
        if (objB->body->unk1D8 > 1e-6f) {
            f32 invSpeed = 1.0f / objB->body->unk1D8;
            objB->body->unk170.x = relVel.x * invSpeed;
            objB->body->unk170.y = relVel.y * invSpeed;
            objB->body->unk170.z = relVel.z * invSpeed;
            objB->body->unk170.w = relVel.w;   /* vmove.w */
        }

        dotNormVel = abs_f(objB->body->unk170.x * contactNormB.x +
                           objB->body->unk170.y * contactNormB.y +
                           objB->body->unk170.z * contactNormB.z);

        Vec4 unscaledNormal;
        unscaledNormal.x = normalA->x * normalVelB;
        unscaledNormal.y = normalA->y * normalVelB;
        unscaledNormal.z = normalA->z * normalVelB;
        unscaledNormal.w = normalA->w * normalVelB;

        factorB = ((-restitution * (0.25f + 0.75f * (dotNormVel * dotNormVel))) * (effMassB * effMassA)) / (timeStep * totalEffMass);
        impulseNormal.x = unscaledNormal.x * factorB;
        impulseNormal.y = unscaledNormal.y * factorB;
        impulseNormal.z = unscaledNormal.z * factorB;
        impulseNormal.w = unscaledNormal.w * factorB;

        impulseTangent.x = negRelX - unscaledNormal.x;
        impulseTangent.y = negRelY - unscaledNormal.y;
        impulseTangent.z = negRelZ - unscaledNormal.z;
        impulseTangent.w = relVel.w - unscaledNormal.w;

        tangLenB = sqrt_f(impulseTangent.x * impulseTangent.x +
                          impulseTangent.y * impulseTangent.y +
                          impulseTangent.z * impulseTangent.z);

        if (tangLenB > 1e-6f) {
            f32 invTang = 1.0f / tangLenB;
            impulseTangent.x *= invTang;
            impulseTangent.y *= invTang;
            impulseTangent.z *= invTang;   /* w kept (vmove.w) */
        }

        if (tangLenB > 0.0001f) {
            f32 normMag = sqrt_f(impulseNormal.x * impulseNormal.x +
                                 impulseNormal.y * impulseNormal.y +
                                 impulseNormal.z * impulseNormal.z);
            f32 maxFriction = -objB->body->unk1B4 * normMag;
            frictionLimitB = -(effMassB * 5.0f);
            if (frictionLimitB <= maxFriction) {
                frictionLimitB = maxFriction;
            }

            /* vaddax ACC = impulse + 0 (drops -0), then vmaddx */
            impulseNormal.x = (impulseNormal.x + 0.0f) + impulseTangent.x * frictionLimitB;
            impulseNormal.y = (impulseNormal.y + 0.0f) + impulseTangent.y * frictionLimitB;
            impulseNormal.z = (impulseNormal.z + 0.0f) + impulseTangent.z * frictionLimitB;
            impulseNormal.w = (impulseNormal.w + 0.0f) + impulseTangent.w * frictionLimitB;
        }

        objB->body->unk1DC = ((objB->phys->unkA4 * objB->body->unk170.y +
                               objB->phys->unkA0 * objB->body->unk170.x) +
                              objB->phys->unkA8 * objB->body->unk170.z) +
                             objB->phys->unkAC * objB->body->unk170.w;

        if ((objB->phys->flags144 & 1) == 0) {
            if ((objB->body->flags1a0 & 0x20) != 0) {
                impulseNormal.y = 0.0f;
            }
            phys_body_add_force_scaled_torque(abs_f(objB->body->unk1DC) * 0.5f + 0.5f,
                          objB->phys, &impulseNormal, contactB);
        }

        objB->body->unk180 = impulseNormal;
        objB->body->flags1a0 |= 0x00800000;
    }
}
