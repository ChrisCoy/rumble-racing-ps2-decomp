/* @orig func_00170A70 0x00170A70 */
#include "ps2types.h"

/*
 * func_00170A70: Updates object / vehicle dynamics, handling timers, forces,
 * audio parameters, collision checks against nearby entities, and angular/linear states.
 */

/* Callee prototypes */
extern void track_set_lod_scale(f32 value);
extern void track_env_set_speed(f32 value);
extern u8 fptoui(f32 value);
extern void math_euler_to_matrix(f32 f12, f32 f13, f32 f14, void *dst);
extern void stream_voice_enqueue(s32 a0, s32 a1, s32 a2);
extern s32 ctos_pick_cue(s32 a0, s32 a1);
extern u32 math_rand_next_b(void);
extern void phys_body_add_force(void *dst, const void *src);
extern void phys_body_add_drag(f32 scale, void *vec);
extern f32 track_query_ground(void *pLastPoly, void *pos, void *outNormal);
extern s32 actor_list_head(void);
extern void fx_vortex_destroy(void *obj);

/* Globals */
#define D_001E83FC (*(f32 *)GP32(-0x3E04))
#define D_001ED1F0 GP32(0x0FF0)
#define D_001ED1F4 GPF32(0x0FF4)
extern u32 D_001EA310[];

typedef struct Vec4 {
    f32 x, y, z, w;
} Vec4;

typedef struct TargetObj {
    u32 flags;            /* 0x00 */
    u8 _pad04[0x0c];      /* 0x04 */
    Vec4 pos;             /* 0x10 */
    u8 _pad20[0x20];      /* 0x20 */
    Vec4 pos40;           /* 0x40 */
    u8 pad50[0x04];       /* 0x50 */
    struct SubObj *sub54; /* 0x54 */
    struct SubObj *sub58; /* 0x58 */
    struct SubObj *sub5C; /* 0x5c */
    struct SubObj *sub60; /* 0x60 */
    u8 pad64;             /* 0x64 */
    u8 typeIndex;         /* 0x65 */
    u8 pad66[2];          /* 0x66 */
    f32 timer68;          /* 0x68 */
    u8 pad6C[4];          /* 0x6c */
    void *ref70;          /* 0x70 */
    u8 pad74[0x04];       /* 0x74 */
    f32 maxSpeed;         /* 0x78 */
    f32 timer7C;          /* 0x7c */
    Vec4 vel80;           /* 0x80 */
    Vec4 vel90;           /* 0x90 */
    Vec4 targetVelA0;     /* 0xa0 */
    Vec4 targetDirB0;     /* 0xb0 */
    Vec4 curVelC0;        /* 0xc0 */
    f32 rollD0;           /* 0xd0 */
    f32 pitchD4;          /* 0xd4 */
    f32 yawD8;            /* 0xd8 */
    f32 deltaDC;          /* 0xdc */
    f32 timerE0;          /* 0xe0 */
    u8 padE4[8];          /* 0xe4 */
    f32 scaleEC;          /* 0xec */
    u8 padF0[4];          /* 0xf0 */
    u8 byteF4;            /* 0xf4 */
    u8 padF5[0x340 - 0xf5];
    f32 wheelRot[4];      /* 0x340 */
    f32 wheelPos[4];      /* 0x350 */
} TargetObj;

typedef struct SubObj {
    u8 pad[0x0c];
    u32 flags0C;
    u8 pad10[0x80];
    u32 field90;
    u32 field94;
    u32 field98;
} SubObj;

typedef struct EntitySub {
    u8 pad00[0x0c];
    struct EntityCore *core; /* 0x0c */
    u8 pad10[0x0c];
    u32 flags1C;             /* 0x1c */
    u32 field20;             /* 0x20 */
    u8 pad24[0x9f4 - 0x24];
    u32 flags9F4;            /* 0x9f4 */
} EntitySub;

typedef struct EntityCore {
    u8 pad00[0x10];
    Vec4 pos10;              /* 0x10 */
    u8 pad20[0x60];
    Vec4 vel80;              /* 0x80 */
    u8 pad90[0x40];
    Vec4 posD0;              /* 0xd0 */
    u8 padE0[0x64];
    u32 flags144;            /* 0x144 */
    u8 pad148[0x1c];
    f32 mass164;             /* 0x164 */
} EntityCore;

typedef struct Entity {
    u8 pad00[0x40];
    Vec4 pos40;              /* 0x40 */
    u8 pad50[0x50];
    s32 next;                /* 0xa0 */
    u8 padA4[0x08];
    void (*callbackAC)(s32, struct Entity *, s32, s32); /* 0xac */
    u8 padB0[0x14];
    s16 counterC4;           /* 0xc4 */
    u8 stateC6;              /* 0xc6 */
    u8 padC7;
    u8 idC8;                 /* 0xc8 */
    u8 padC9[0x0b];
    u32 flagsD4;             /* 0xd4 */
    u8 padD8[0x18];
    u32 flagsF0;             /* 0xf0 */
    u8 padF4[0x08];
    s32 stateFC;             /* 0xfc */
    u8 pad100[0x08];
    EntitySub *subA8;        /* 0xa8 (offset in entity loop is 0xa8) */
} Entity;

static inline f32 random_range(void) {
    u32 r = math_rand_next_b();
    union {
        u32 u;
        f32 f;
    } pun;
    pun.u = (r & 0x007FFFFF) | 0x3F800000;
    return (1.0f - (pun.f - 1.0f) * 2.0f) * 0.625f;
}

void fx_vortex_update(TargetObj *obj, f32 dt) {
    f32 f1;
    f32 ratio;

    if (obj->flags & 0x40000000) {
        if (obj->sub58) {
            obj->sub58->flags0C |= 0x20000000;
            obj->sub58 = 0;
        }
        if (obj->sub5C) {
            obj->sub5C->flags0C |= 0x20000000;
            obj->sub5C = 0;
        }
        if (obj->sub54) {
            obj->sub54->field94 = 0;
            obj->sub54->field90 = 0;
            obj->sub54->flags0C |= 0x00200000;
        }

        obj->timer68 -= dt;
        ratio = obj->timer68 / 3.0f;
        obj->byteF4 = fptoui(ratio * 128.0f);
        obj->scaleEC = ratio * 0.3125f;
        obj->timerE0 = 4.6875f - ratio * 4.6875f;
        track_set_lod_scale(ratio * 0.5f);
        track_env_set_speed(ratio * 0.0015f);
        D_001E83FC = ratio * 0.25f;

        if (obj->timer68 <= 0.0f) {
            track_set_lod_scale(0.0f);
            track_env_set_speed(0.0f);
            D_001E83FC = 0.0f;
            fx_vortex_destroy(obj);
            D_001ED1F0 = 0;
            return;
        }
    }

    if (obj->timerE0 > 0.0f) {
        obj->byteF4 = fptoui(128.0f - (obj->timerE0 / 4.6875f) * 128.0f);
    } else {
        obj->byteF4 = 0x80;
    }

    D_001ED1F4 += dt * 3.0f;
    if (D_001ED1F4 > 0.5f) {
        D_001ED1F4 = 0.0f;
    }

    if (obj->timerE0 > 0.0f && !(obj->flags & 0x40000000)) {
        f32 invRatio = 1.0f - obj->timerE0 / 4.6875f;
        track_set_lod_scale(invRatio * 0.5f);
        track_env_set_speed(invRatio * 0.0015f);
        D_001E83FC = invRatio * 0.25f;
        obj->timerE0 -= dt * 1.875f;

        if (obj->timerE0 <= 0.0f) {
            track_set_lod_scale(0.5f);
            track_env_set_speed(0.0015f);
            D_001E83FC = invRatio * 0.25f;
            obj->timerE0 = 0.0f;
            if (obj->sub58) {
                obj->sub58->flags0C &= ~0x01000000;
            }
            if (obj->sub5C) {
                obj->sub5C->flags0C &= ~0x01000000;
            }
            if (obj->sub54) {
                obj->sub54->flags0C &= ~0x01000000;
            }
        }
    }

    obj->timer7C -= dt;
    if ((obj->flags & 1) || (obj->timer7C <= 0.0f)) {
        obj->timer7C = 2.0f;
        obj->targetDirB0.x = random_range();
        obj->targetDirB0.z = random_range();
        obj->yawD8 = random_range();

        if ((obj->flags & 2) && (obj->targetDirB0.z * obj->targetVelA0.z + obj->targetDirB0.x * obj->targetVelA0.x > 0.0f)) {
            obj->targetDirB0.x = -obj->targetDirB0.x;
            obj->targetDirB0.y = -obj->targetDirB0.y;
            obj->targetDirB0.z = -obj->targetDirB0.z;
            obj->targetDirB0.w = -obj->targetDirB0.w;
        }
        obj->flags &= ~1;
    }

    obj->pitchD4 += obj->yawD8 * dt;
    if (obj->pitchD4 > 0.625f) {
        obj->pitchD4 = 0.625f;
    } else if (obj->pitchD4 < -0.625f) {
        obj->pitchD4 = -0.625f;
    }

    obj->rollD0 += obj->pitchD4 * dt;
    if (obj->rollD0 > 0.625f) {
        obj->rollD0 = 0.625f;
    } else if (obj->rollD0 < -0.625f) {
        obj->rollD0 = -0.625f;
    }

    obj->pitchD4 += obj->yawD8 * dt;

    /* VU0 vector math via structs */
    obj->curVelC0.x += obj->targetDirB0.x * dt;
    obj->curVelC0.y += obj->targetDirB0.y * dt;
    obj->curVelC0.z += obj->targetDirB0.z * dt;
    obj->curVelC0.w += obj->targetDirB0.w * dt;

    f32 curLenSq = obj->curVelC0.x * obj->curVelC0.x +
                   obj->curVelC0.y * obj->curVelC0.y +
                   obj->curVelC0.z * obj->curVelC0.z +
                   obj->curVelC0.w * obj->curVelC0.w;
    f32 curSpeed = ps2_sqrtf(curLenSq);

    if (curSpeed > 1.25f) {
        f32 invSpeed = ps2_rsqrt_div_rz(1.0f, curLenSq);
        obj->curVelC0.x = (obj->curVelC0.x * invSpeed) * 1.25f;
        obj->curVelC0.y = (obj->curVelC0.y * invSpeed) * 1.25f;
        obj->curVelC0.z = (obj->curVelC0.z * invSpeed) * 1.25f;
        obj->curVelC0.w = (obj->curVelC0.w * invSpeed) * 1.25f;
    }

    obj->targetVelA0.x += obj->curVelC0.x * dt;
    obj->targetVelA0.y += obj->curVelC0.y * dt;
    obj->targetVelA0.z += obj->curVelC0.z * dt;
    obj->targetVelA0.w += obj->curVelC0.w * dt;

    f32 targetLenSq = obj->targetVelA0.x * obj->targetVelA0.x +
                      obj->targetVelA0.y * obj->targetVelA0.y +
                      obj->targetVelA0.z * obj->targetVelA0.z +
                      obj->targetVelA0.w * obj->targetVelA0.w;
    f32 targetSpeed = ps2_sqrtf(targetLenSq);

    if (targetSpeed > obj->maxSpeed) {
        f32 invTarg = ps2_rsqrt_div_rz(1.0f, targetLenSq);
        obj->targetVelA0.x = (obj->targetVelA0.x * invTarg) * obj->maxSpeed;
        obj->targetVelA0.y = (obj->targetVelA0.y * invTarg) * obj->maxSpeed;
        obj->targetVelA0.z = (obj->targetVelA0.z * invTarg) * obj->maxSpeed;
        obj->targetVelA0.w = (obj->targetVelA0.w * invTarg) * obj->maxSpeed;
    }

    if (targetSpeed > obj->maxSpeed * 0.75f) {
        obj->flags |= 2;
        if (obj->targetDirB0.z * obj->targetVelA0.z + obj->targetDirB0.x * obj->targetVelA0.x > 0.0f) {
            obj->flags |= 1;
        }
    } else {
        obj->flags &= ~2;
    }

    obj->pos40.x = obj->vel90.x + obj->targetVelA0.x;
    obj->pos40.y = obj->vel90.y + obj->targetVelA0.y;
    obj->pos40.z = obj->vel90.z + obj->targetVelA0.z;
    obj->pos40.w = obj->vel90.w + obj->targetVelA0.w;

    u8 stackBuf[0x20];
    *(u32 *)&stackBuf[0x0c] = 0;
    f32 retVal = track_query_ground(&obj->ref70, &obj->pos40, stackBuf);

    if (obj->ref70 == 0) {
        if (obj->sub60) {
            obj->sub60->field98 = 0xFFFFFFFE;
        }
    } else {
        obj->typeIndex = *(u8 *)((u8 *)obj->ref70 + 0x0b);
        if (obj->typeIndex < 0x14) {
            u32 *dataPtr = (u32 *)((u8 *)&D_001EA310 + obj->typeIndex * 0x14);
            if (obj->sub60) {
                obj->sub60->field98 = *dataPtr;
            }
        }
    }

    if (obj->ref70 != 0) {
        obj->pos40.y = retVal;
    }
    obj->pos40.y += obj->timerE0;

    obj->vel80 = obj->vel90;
    obj->vel80.y += obj->deltaDC;

    for (s32 i = 0; i < 4; i++) {
        u8 *wmat = (u8 *)obj + 0x100 + i * 0x90;
        obj->wheelPos[i] += obj->wheelRot[i] * dt;
        math_euler_to_matrix(obj->wheelPos[i], 0.0f, 0.0f, wmat);
        *(Vec4 *)(wmat + 0x30) = obj->vel80;
    }

    /* Iterate linked entities */
    s32 entAddr = actor_list_head();
    while (entAddr != 0) {
        Entity *ent = (Entity *)entAddr;
        if (obj->pad64 != ent->idC8 && (ent->stateC6 != 2 || !(ent->flagsF0 & 2))) {
            EntitySub *sub = *(EntitySub **)((u8 *)ent + 0xa8);
            if (sub == 0) {
                if (ent->stateC6 == 2) {
                    f32 dx = obj->pos40.x - ent->pos40.x;
                    f32 dz = obj->pos40.z - ent->pos40.z;
                    if (dx * dx + dz * dz < 39.0625f) {
                        if (ent->stateFC >= 0) {
                            ent->callbackAC(8, ent, 0, 0);
                        }
                        if (!(ent->flagsD4 & 4)) {
                            ent->counterC4--;
                        }
                    }
                }
            } else if (!(sub->core->flags144 & 1) && !(sub->flags1C & 1) && (!(sub->flags1C & 0x01000000) || !(sub->flags9F4 & 0x2000))) {
                f32 diffX = obj->pos40.x - sub->core->posD0.x;
                f32 diffY = obj->pos40.y - sub->core->posD0.y;
                f32 diffZ = obj->pos40.z - sub->core->posD0.z;
                f32 distSq = diffX * diffX + diffZ * diffZ;

                if (distSq < 39.0625f) {
                    if (!(sub->flags1C & 0x00800000)) {
                        f32 distY = diffY + 1.5625f;
                        if (distY <= 1.5625f) {
                            f32 distXZ = SQRT(distSq);
                            f32 normX = diffX / distXZ;
                            f32 normZ = diffZ / distXZ;
                            f32 forceX, forceZ;

                            if (distXZ < 0.0625f) {
                                forceX = -normX * 4892.8f;
                                forceZ = -normZ * 4892.8f;
                            } else {
                                f32 factor = (1.0f - (distXZ - 0.0625f) / 6.1875f) * 444.7998f + 4448.0f;
                                forceX = normX * factor;
                                forceZ = normZ * factor;
                            }

                            f32 adjForceX = forceX - forceZ * 0.5f;
                            f32 adjForceZ = forceZ + adjForceX * 0.5f;
                            f32 forceY = 0.0f;

                            if (distSq <= 14.0625f) {
                                forceY = (distY / 1.5625f) * 4003.2f * (1.0f - distSq / 39.0625f);
                                sub->flags1C |= 0x42000000;
                                if (ent->stateC6 == 1) {
                                    s32 res = ctos_pick_cue(0x31, 0x0f);
                                    if (res >= 0) {
                                        stream_voice_enqueue(res, (s32)ent, 1);
                                    }
                                }
                            }

                            f32 massFactor = sub->core->mass164 / 453.4f;
                            f32 forceVec[4] __attribute__((aligned(16))); /* original: sp+0x90, scaled in place */
                            forceVec[0] = adjForceX * massFactor;
                            forceVec[1] = forceY * massFactor;
                            forceVec[2] = adjForceZ * massFactor;
                            forceVec[3] = 0.0f;
                            phys_body_add_force(sub->core, forceVec);
                            phys_body_add_drag(massFactor * 640.0f, sub->core);

                            sub->core->pos10.x += adjForceX * massFactor * 0.0625f;
                            sub->core->pos10.y += forceY * massFactor * 0.0625f;
                            sub->core->pos10.z += adjForceZ * massFactor * 0.0625f;

                            f32 offsetMag = -(massFactor * 50.0f);
                            sub->core->pos10.x += sub->core->vel80.x * offsetMag;
                            sub->core->pos10.y += sub->core->vel80.y * offsetMag;
                            sub->core->pos10.z += sub->core->vel80.z * offsetMag;
                            sub->core->pos10.w += sub->core->vel80.w * offsetMag;

                            if (!(ent->flagsD4 & 4)) {
                                ent->counterC4--;
                            }
                        }
                    }
                } else {
                    sub->flags1C &= ~0x40800000;
                    sub->field20 = 0;
                }
            }
        }
        entAddr = *(s32 *)((u8 *)entAddr + 0xa0);
    }
}
