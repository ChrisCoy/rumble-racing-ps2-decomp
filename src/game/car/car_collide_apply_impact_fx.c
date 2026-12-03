/* @orig func_001410D0 0x001410D0 */
#include "ps2types.h"

/*
 * Collision/impact reaction and particle effect generator between two objects.
 * Applies angular/linear impulse vectors to object A based on object B and impact magnitude.
 *
 * Notice: VU0 / COP2 vector instructions (lqc2, qmtc2, vmulbc, sqc2, vadd) and 128-bit
 * loads/stores (lq/sq) appear in the original binary and can be represented using 128-bit
 * vector or float components / u128.
 */

typedef struct Vector4 {
    f32 x, y, z, w;
} Vector4;

typedef struct ParticleEffectParams {
    Vector4 pos;       /* sp+0x20 .. sp+0x2F */
    s32 type;          /* sp+0x30 = 2 */
    f32 radius1;       /* sp+0x34 */
    f32 radius2;       /* sp+0x38 */
    u32 unk3c;         /* sp+0x3C = 0xbd000000 (-0.03125f) */
    f32 unk40;         /* sp+0x40 = 0.5f */
    f32 unk44;         /* sp+0x44 = 0.5f */
    f32 unk48;         /* sp+0x48 = 0.7f (0x3f333333) */
    f32 unk4c;         /* sp+0x4C */
    f32 unk50;         /* sp+0x50 = 0.3f (0x3e99999a) */
    void *target;      /* sp+0x54 */
} ParticleEffectParams;

typedef struct ObjectSubB {
    u8 pad0[0x74];
    f32 scale;         /* +0x74 */
    u8 pad78[0x50];
    u8 teamOrType;     /* +0xC8 */
} ObjectSubB;

typedef struct ObjectSubA {
    u8 pad0[0x60];
    Vector4 vel;       /* +0x60 */
    u8 pad70[0x10];
    Vector4 angVel;    /* +0x80 */
    u8 pad90[0x10];
    Vector4 axis;      /* +0xA0 */
    u8 padB0[0x20];
    Vector4 pos;       /* +0xD0 */
} ObjectSubA;

_Static_assert(__builtin_offsetof(ObjectSubA, angVel) == 0x80, "angVel");
_Static_assert(__builtin_offsetof(ObjectSubA, axis) == 0xA0, "axis");
_Static_assert(__builtin_offsetof(ObjectSubA, pos) == 0xD0, "pos");

typedef struct Object {
    u8 pad0[0xC];
    ObjectSubA *subA;      /* +0x0C */
    u8 pad10[0xC];
    u32 flags1c;           /* +0x1C */
    u8 pad20[0x9D4];
    u32 stateFlags;        /* +0x9F4 */
    u8 pad9F8[0x10];
    ObjectSubB *subB;      /* +0xA08 */
} Object;

extern void fx_wave_spawn(ParticleEffectParams *params); /* func_001D79D0 */

void car_collide_apply_impact_fx(Object *objA, Object *objB, u32 flagsA2, u32 flagsA3, f32 impactPower, s32 spawnEffect)
{
    f32 normPower;
    f32 angularScale;
    f32 velScale;
    Vector4 scaledVec;

    if (objA->subB->teamOrType == objB->subB->teamOrType) {
        return;
    }
    if ((objA->stateFlags & 0x2008) != 0) {
        return;
    }

    if (impactPower <= 7.5f) {
        normPower = impactPower / 7.5f;
    } else {
        normPower = 1.0f;
    }

    if ((flagsA3 & 0xC) != 0) {
        f32 bonus = normPower * 1.125f;
        if (bonus > 0.75f) {
            bonus = 0.75f;
        }
        objA->subA->vel.y += bonus;   /* lwc1/swc1 0x64(subA) */
        velScale = normPower;
    } else {
        velScale = normPower * 0.5f;
    }

    /* Scale and accumulate velocity from objB */
    {
        f32 factor = normPower * 0.5f;
        if (factor > 0.45f) {
            factor = 0.45f;
        }
        scaledVec.x = objB->subA->vel.x * factor;
        scaledVec.y = objB->subA->vel.y * factor;
        scaledVec.z = objB->subA->vel.z * factor;
        scaledVec.w = objB->subA->vel.w * factor;

        objA->subA->vel.x += scaledVec.x;
        objA->subA->vel.y += scaledVec.y;
        objA->subA->vel.z += scaledVec.z;
        objA->subA->vel.w += scaledVec.w;
    }

    /* Angular impulse */
    angularScale = velScale * 25.132742f;
    if (angularScale > 22.0f) {
        angularScale = 22.0f;
    }

    if ((flagsA2 & 4) != 0) {
        f32 negScale = -angularScale;
        scaledVec.x = objA->subA->axis.x * negScale;
        scaledVec.y = objA->subA->axis.y * negScale;
        scaledVec.z = objA->subA->axis.z * negScale;
        scaledVec.w = objA->subA->axis.w * negScale;
    } else {
        scaledVec.x = objA->subA->axis.x * angularScale;
        scaledVec.y = objA->subA->axis.y * angularScale;
        scaledVec.z = objA->subA->axis.z * angularScale;
        scaledVec.w = objA->subA->axis.w * angularScale;
    }

    objA->subA->angVel.x += scaledVec.x;
    objA->subA->angVel.y += scaledVec.y;
    objA->subA->angVel.z += scaledVec.z;
    objA->subA->angVel.w += scaledVec.w;

    objA->flags1c |= 0x22000000;

    if (spawnEffect != 0) {
        ParticleEffectParams params;

        params.pos = objA->subA->pos;
        params.type = 2;
        params.radius1 = objA->subB->scale * 0.5f;
        params.radius2 = objA->subB->scale * 2.0f;
        params.unk3c = 0xBD000000;
        params.unk40 = 0.5f;
        params.unk44 = 0.5f;
        params.unk48 = 0.7f;
        params.unk4c = normPower * 0.4f;
        params.unk50 = 0.3f;
        params.target = &objA->subA->axis;

        fx_wave_spawn(&params);
    }
}

_Static_assert(__builtin_offsetof(Object, stateFlags) == 0x9F4, "9f4");
_Static_assert(__builtin_offsetof(Object, subB) == 0xA08, "a08");
_Static_assert(__builtin_offsetof(ObjectSubB, teamOrType) == 0xC8, "c8");
