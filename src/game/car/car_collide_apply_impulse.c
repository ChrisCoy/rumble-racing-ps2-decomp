/* @orig func_00140E30 0x00140E30 */
#include "ps2types.h"

/*
 * Collision response / physics impulse calculation between two objects.
 * Scales impulse vectors based on relative speed and applies rotation / linear velocity,
 * then optionally triggers an effect/sound via func_001D79D0.
 */

struct EffectParams {
    f32 pos[4];      /* 0x20 - 0x2C: Vector4 copied from objA->sub->pos */
    s32 type;        /* 0x30: 2 */
    f32 scale1;      /* 0x34 */
    f32 scale2;      /* 0x38 */
    u32 flags1;      /* 0x3C: 0xbd000000 */
    f32 param1;      /* 0x40: 0.5f */
    f32 param2;      /* 0x44: 0.5f */
    f32 param3;      /* 0x48: 0.7f (0x3f333333) */
    f32 param4;      /* 0x4C */
    f32 param5;      /* 0x50: 0.3f (0x3e99999a) */
    void *target;    /* 0x54: objA->sub + 0xa0 */
};

struct ObjSub {
    u8 pad0[0x60];
    f32 vel[4];          /* 0x60 */
    f32 field_70[4];     /* 0x70 */
    f32 angVel[4];       /* 0x80 */
    u8 pad90[0x10];
    u8 target_offset[0x20]; /* 0xa0 */
    f32 impulse[4];      /* 0xc0 */
    f32 pos[4];          /* 0xd0 */
};

struct ObjSub2 {
    u8 pad0[0x74];
    f32 radius;          /* 0x74 */
    u8 pad78[0x50];
    u8 team_id;          /* 0xc8 */
};

struct GameObject {
    u8 pad0[0xc];
    struct ObjSub *sub;  /* 0x0c */
    u8 pad10[0xc];
    u32 flags;           /* 0x1c */
    u8 pad20[0x9d4];
    u32 state_flags;     /* 0x9f4 */
    u8 pad9f8[0x10];
    struct ObjSub2 *sub2; /* 0xa08 */
};

extern void fx_wave_spawn(void *params);

void car_collide_apply_impulse(struct GameObject *objA, struct GameObject *objB, u32 flag, u32 mode, f32 speed, s32 triggerEffect)
{
    f32 ratio;
    f32 factorA;
    f32 factorB;
    f32 rotScale;
    f32 temp_vec[4];
    struct EffectParams fx;

    if (objA->sub2->team_id == objB->sub2->team_id) {
        return;
    }

    if ((objA->state_flags & 0x2008) != 0) {
        return;
    }

    if (speed <= 7.5f) {
        ratio = speed / 7.5f;
    } else {
        ratio = 1.0f;
    }

    if ((mode & 0xc) != 0) {
        f32 step = ratio * 0.75f;
        if (step > 0.75f) {
            step = 0.75f;
        }
        objA->sub->vel[1] += step; /* offset 0x64 */
        factorA = ratio;
    } else {
        factorA = ratio * 0.5f;
    }

    factorB = ratio * 0.5f;
    if (factorB > 0.45f) {
        factorB = 0.45f;
    }

    /* COP2 vector operations: scale objB->vel and add into objA->vel */
    objA->sub->vel[0] += objB->sub->vel[0] * factorB;
    objA->sub->vel[1] += objB->sub->vel[1] * factorB;
    objA->sub->vel[2] += objB->sub->vel[2] * factorB;
    objA->sub->vel[3] += objB->sub->vel[3] * factorB;

    rotScale = factorA * 25.132742f; /* 8 * pi */
    if (rotScale > 22.0f) {
        rotScale = 22.0f;
    }

    if ((flag & 1) == 0) {
        rotScale = -rotScale;
    }

    /* COP2 vector operations: scale objA->impulse and add into objA->angVel */
    temp_vec[0] = objA->sub->impulse[0] * rotScale;
    temp_vec[1] = objA->sub->impulse[1] * rotScale;
    temp_vec[2] = objA->sub->impulse[2] * rotScale;
    temp_vec[3] = objA->sub->impulse[3] * rotScale;

    objA->sub->angVel[0] += temp_vec[0];
    objA->sub->angVel[1] += temp_vec[1];
    objA->sub->angVel[2] += temp_vec[2];
    objA->sub->angVel[3] += temp_vec[3];

    objA->flags |= 0x22000000;

    if (triggerEffect != 0) {
        fx.pos[0] = objA->sub->pos[0];
        fx.pos[1] = objA->sub->pos[1];
        fx.pos[2] = objA->sub->pos[2];
        fx.pos[3] = objA->sub->pos[3];

        fx.type = 2;
        fx.scale1 = objA->sub2->radius * 0.5f;
        fx.scale2 = objA->sub2->radius * 2.0f;
        fx.flags1 = 0xbd000000;
        fx.param1 = 0.5f;
        fx.param2 = 0.5f;
        fx.param3 = 0.7f;
        fx.param4 = ratio * 0.4f;
        fx.param5 = 0.3f;
        fx.target = (void *)((u8 *)objA->sub + 0xa0);

        fx_wave_spawn(&fx);
    }
}
