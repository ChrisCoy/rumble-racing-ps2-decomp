/* @orig func_0017CC60 0x0017CC60 */
#include "ps2types.h"

/* Forward declarations of callees */
extern f32 math_atanf(f32);
extern void actor_destroy(void *);
extern void ai_vehicle_update_pose(void *);
extern void ai_vehicle_follow_path(void *, s32);
extern void ai_vehicle_integrate_angles(f32, void *);

/* Global lookup table */
extern f32 *D_00000954;
#define D_0017D620 D_00000954

typedef struct TrackPoint {
    f32 unk0;
    f32 pos[3];
    u8 pad[16];
} TrackPoint;

typedef struct VehicleFollower {
    f32 dir[3];           /* 0x00 */
    u8 pad_0c[0x18];      /* 0x0C */
    f32 targetSpeed;      /* 0x24 */
    f32 maxSpeed;         /* 0x28 */
    f32 speedStep;        /* 0x2C */
    f32 cornerLookahead;  /* 0x30 */
    u8 pad_34[0x4];       /* 0x34 */
    f32 heightOffset;     /* 0x38 */
    u8 pad_3c[0x4];       /* 0x3C */
    TrackPoint *points;   /* 0x40 (from s1=0xF0: offset 0x00) */
    u8 pad_44[0x20];      /* 0x44 */
    f32 progress;         /* 0x64 (0x24 in s1) */
    f32 segmentLength;    /* 0x68 (0x28 in s1) */
    f32 nextSegLen;       /* 0x6C (0x2C in s1) */
    f32 leadDist;         /* 0x70 (0x30 in s1) */
    u8 pad_74[0x4];       /* 0x74 */
    f32 extraHeight;      /* 0x78 (0x38 in s1) */
    u8 pad_7c[0x10];      /* 0x7C */
    f32 baseSpeed;        /* 0x8C (0x4C in s1) */
    f32 currentSpeed;     /* 0x90 (0x50 in s1) */
    f32 speedFactor;      /* 0x94 (0x54 in s1) */
    f32 accelRate;        /* 0x98 (0x58 in s1) */
    f32 decelRate;        /* 0x9C (0x5C in s1) */
    u8 pad_a0[0x4];       /* 0xA0 */
    u32 flags;            /* 0xA4 (0x64 in s1) */
    s32 speedTimer;       /* 0xA8 (0x68 in s1) */
    s16 currentIdx;       /* 0xAC (0x6C in s1) */
    s16 targetIdx;        /* 0xAE (0x6E in s1) */
    s16 prevIdx;          /* 0xB0 (0x70 in s1) */
    s16 historyIdx;       /* 0xB2 (0x72 in s1) */
    f32 yawPrev;          /* 0xB4 (0x74 in s1) */
    f32 yawCur;           /* 0xB8 (0x78 in s1) */
    f32 yawTarget;        /* 0xBC (0x7C in s1) */
    f32 pitchPrev;        /* 0xC0 (0x80 in s1) */
    f32 pitchCur;         /* 0xC4 (0x84 in s1) */
    f32 pitchTarget;      /* 0xC8 (0x88 in s1) */
    f32 rollCur;          /* 0xCC (0x8C in s1) */
    f32 rollTarget;       /* 0xD0 (0x90 in s1) */
    u8 pad_d4[0x4];       /* 0xD4 */
    f32 velocity;         /* 0xD8 (0x98 in s1) */
    u8 pad_dc[0x4];       /* 0xDC */
    f32 sinYaw;           /* 0xE0 (0xA0 in s1) */
    f32 cosPitch;         /* 0xE4 (0xA4 in s1) */
    f32 cosYaw;           /* 0xE8 (0xA8 in s1) */
    u8 pad_ec[0x4];       /* 0xEC */
    f32 nextDir[3];       /* 0xF0 (0xB0 in s1) */
} VehicleFollower;

/*
 * func_0017CC60: Updates vehicle spline/follower state along a track,
 * progressing waypoints, interpolating position, heading angles, and adjusting speed.
 */
u32 ai_vehicle_update_path(void *obj, s32 delta) {
    VehicleFollower *v = (VehicleFollower *)obj;
    u8 *s1 = (u8 *)obj + 0xF0;
    u32 retStatus = 0;
    f32 deltaF;
    f32 stepDist;

    if (*(s32 *)(s1 + 0x68) != 0) {
        s32 t = *(s32 *)(s1 + 0x68);
        s32 sign = t >> 31;
        s32 absDiff = ((sign + t) ^ sign) - delta;
        if (absDiff < 0) {
            if (!(*(u32 *)(s1 + 0x64) & 0x8000)) {
                *(f32 *)(s1 + 0x50) = *(f32 *)(s1 + 0x4C);
            } else {
                *(f32 *)(s1 + 0x50) = *(f32 *)(s1 + 0x4C) * *(f32 *)(s1 + 0x54);
            }
            absDiff = 0;
        }
        if (*(s32 *)(s1 + 0x68) < 0) {
            *(s32 *)(s1 + 0x68) = -absDiff;
        } else {
            *(s32 *)(s1 + 0x68) = absDiff;
        }
    }

    if (v->velocity < *(f32 *)(s1 + 0x50) && *(s32 *)(s1 + 0x68) == 0) {
        v->velocity += *(f32 *)(s1 + 0x58) * (f32)delta;
        if (*(f32 *)(s1 + 0x50) < v->velocity) {
            v->velocity = *(f32 *)(s1 + 0x50);
        }
    }

    if (*(f32 *)(s1 + 0x50) < v->velocity) {
        v->velocity -= *(f32 *)(s1 + 0x5C) * (f32)delta;
        if (v->velocity < *(f32 *)(s1 + 0x50)) {
            v->velocity = *(f32 *)(s1 + 0x50);
        }
        if (v->velocity < 0.0f) {
            v->velocity = 0.0f;
        }
    }

    deltaF = (f32)delta;
    stepDist = v->velocity * deltaF;
    if (stepDist <= 0.0f) {
        return 0;
    }

    while (1) {
        *(f32 *)(s1 + 0x24) += stepDist;
        if (*(f32 *)(s1 + 0x24) < *(f32 *)(s1 + 0x28)) {
            break;
        }

        if (*(s16 *)(s1 + 0x6E) < 0) {
            ai_vehicle_follow_path(obj, 0);
            if (*(s16 *)(s1 + 0x6E) < 0) {
                if (*(s16 *)(s1 + 0x6E) == -2 && (*(u32 *)(s1 + 0x64) & 0x4000)) {
                    actor_destroy(obj);
                } else {
                    *(u32 *)(s1 + 0x64) |= 0x20;
                    v->velocity = 0.0f;
                    *(f32 *)(s1 + 0x24) = *(f32 *)(s1 + 0x28);
                }
                return 0;
            }
            retStatus |= 2;
            v->dir[0] = *(f32 *)(s1 + 0xB0);
            v->dir[1] = *(f32 *)(s1 + 0xB4);
            v->dir[2] = *(f32 *)(s1 + 0xB8);
        } else {
            if (*(u32 *)(s1 + 0x64) & 0x400) {
                if (*(f32 *)(s1 + 0x84) != *(f32 *)(s1 + 0x88) && !(*(u32 *)(s1 + 0x64) & 0x80)) {
                    s32 angleIdx;
                    *(f32 *)(s1 + 0x80) = *(f32 *)(s1 + 0x88);
                    *(f32 *)(s1 + 0x84) = *(f32 *)(s1 + 0x88);
                    retStatus |= 2;
                    angleIdx = ((s32)(*(f32 *)(s1 + 0x88) * 2607.5945f) + 0x1000) & 0x3FFF;
                    *(f32 *)(s1 + 0xA4) = D_0017D620[angleIdx];
                }
                if (*(f32 *)(s1 + 0x78) != *(f32 *)(s1 + 0x7C) && !(*(u32 *)(s1 + 0x64) & 0x800)) {
                    s32 rawAngle = (s32)(*(f32 *)(s1 + 0x7C) * 2607.5945f);
                    *(f32 *)(s1 + 0x74) = *(f32 *)(s1 + 0x7C);
                    *(f32 *)(s1 + 0x78) = *(f32 *)(s1 + 0x7C);
                    retStatus |= 2;
                    *(f32 *)(s1 + 0xA0) = D_0017D620[rawAngle & 0x3FFF];
                    *(f32 *)(s1 + 0xA8) = D_0017D620[(rawAngle + 0x1000) & 0x3FFF];
                }
            }
            if (((*(u32 *)(s1 + 0x64) >> 28) & 3) == 1) {
                *(u32 *)(s1 + 0x64) = (*(u32 *)(s1 + 0x64) & 0xCFFFFFFF) | 0x20000000;
            }
            v->dir[0] = *(f32 *)(s1 + 0xB0);
            v->dir[1] = *(f32 *)(s1 + 0xB4);
            v->dir[2] = *(f32 *)(s1 + 0xB8);
        }

        if (*(s16 *)(s1 + 0x70) == *(s16 *)(s1 + 0x6E) && (*(u32 *)(s1 + 0x64) & 0x200)) {
            ai_vehicle_update_pose(obj);
            if (!(*(u32 *)(s1 + 0x64) & 0x800)) {
                f32 dirZ = v->dir[2];
                f32 dirX = v->dir[0];
                f32 angle;
                if (dirZ == 0.0f) {
                    if (dirX < 0.0f) {
                        angle = -1.5707964f;
                    } else {
                        angle = 1.5707964f;
                    }
                } else {
                    f32 ratio = dirX / dirZ;
                    if (dirZ < 0.0f) {
                        if (dirX < 0.0f) {
                            angle = math_atanf(ratio) - 3.1415927f;
                        } else {
                            angle = math_atanf(ratio) + 3.1415927f;
                        }
                    } else {
                        angle = math_atanf(ratio);
                    }
                }
                *(f32 *)(s1 + 0x7C) = angle;
                *(f32 *)(s1 + 0x74) = angle;
                *(f32 *)(s1 + 0x78) = angle;
                retStatus = 3;
            } else {
                retStatus = 3;
            }
        }

        *(s16 *)(s1 + 0x72) = *(s16 *)(s1 + 0x70);
        *(s16 *)(s1 + 0x70) = *(s16 *)(s1 + 0x6C);
        *(s16 *)(s1 + 0x6C) = *(s16 *)(s1 + 0x6E);
        *(s16 *)(s1 + 0x6E) = -1;

        stepDist = *(f32 *)(s1 + 0x24) - (f32)((s32)*(f32 *)(s1 + 0x28) << 8);
        *(f32 *)(s1 + 0x28) = *(f32 *)(s1 + 0x2C);
        *(f32 *)(s1 + 0x24) = 0.0f;
        if (stepDist <= 0.0f || (*(u32 *)(s1 + 0x64) & 0x20)) {
            goto post;
        }
    }

    retStatus |= 1;
    {
        f32 segLen = *(f32 *)(s1 + 0x28);
        f32 ratio = (segLen > 0.0f) ? (*(f32 *)(s1 + 0x24) / segLen) : 1.0f;
        u8 *pts = *(u8 **)s1;
        u8 *pCur = pts + (*(s16 *)(s1 + 0x6C) << 5);
        u8 *pPrev = pts + (*(s16 *)(s1 + 0x70) << 5);
        u32 mode;

        *(f32 *)((u8 *)obj + 0x40) = *(f32 *)(pPrev + 4) + ratio * (*(f32 *)(pCur + 4) - *(f32 *)(pPrev + 4));
        {
            f32 h = *(f32 *)(pPrev + 8) + ratio * (*(f32 *)(pCur + 8) - *(f32 *)(pPrev + 8));
            if (!(*(u32 *)(s1 + 0x64) & 8)) {
                h += *(f32 *)(s1 + 0x38);
            }
            *(f32 *)((u8 *)obj + 0x44) = h;
        }
        *(f32 *)((u8 *)obj + 0x48) = *(f32 *)(pPrev + 12) + ratio * (*(f32 *)(pCur + 12) - *(f32 *)(pPrev + 12));

        mode = (*(u32 *)(s1 + 0x64) >> 28) & 3;
        if (mode == 2) {
            if (*(f32 *)(s1 + 0x24) < *(f32 *)(s1 + 0x30)) {
                retStatus = 3;
                if (!(*(u32 *)(s1 + 0x64) & 0x400)) {
                    ai_vehicle_integrate_angles(*(f32 *)(s1 + 0x24), obj);
                }
            } else {
                if (!(*(u32 *)(s1 + 0x64) & 0x400)) {
                    if (!(*(u32 *)(s1 + 0x64) & 0x800)) {
                        *(f32 *)(s1 + 0x74) = *(f32 *)(s1 + 0x7C);
                        *(f32 *)(s1 + 0x78) = *(f32 *)(s1 + 0x7C);
                    }
                    if (!(*(u32 *)(s1 + 0x64) & 0x80)) {
                        *(f32 *)(s1 + 0x80) = *(f32 *)(s1 + 0x88);
                        *(f32 *)(s1 + 0x84) = *(f32 *)(s1 + 0x88);
                    }
                }
                *(u32 *)(s1 + 0x64) &= 0xCFFFFFFF;
                if (*(u32 *)(s1 + 0x64) & 0x10) {
                    *(f32 *)(s1 + 0x90) = 0.0f;
                    *(f32 *)(s1 + 0x8C) = 0.0f;
                }
            }
            if (!(*(u32 *)(s1 + 0x64) & 0x400)) {
                if (!(*(u32 *)(s1 + 0x64) & 0x80)) {
                    s32 angleIdx = ((s32)(*(f32 *)(s1 + 0x84) * 2607.5945f) + 0x1000) & 0x3FFF;
                    *(f32 *)(s1 + 0xA4) = D_0017D620[angleIdx];
                }
                if (!(*(u32 *)(s1 + 0x64) & 0x800)) {
                    s32 rawAngle = (s32)(*(f32 *)(s1 + 0x78) * 2607.5945f);
                    *(f32 *)(s1 + 0xA0) = D_0017D620[rawAngle & 0x3FFF];
                    *(f32 *)(s1 + 0xA8) = D_0017D620[(rawAngle + 0x1000) & 0x3FFF];
                }
            }
        } else if (mode == 1 && (*(f32 *)(s1 + 0x28) - *(f32 *)(s1 + 0x24) < *(f32 *)(s1 + 0x30))) {
            if (!(*(u32 *)(s1 + 0x64) & 0x400)) {
                retStatus = 3;
                ai_vehicle_integrate_angles(-(*(f32 *)(s1 + 0x28) - *(f32 *)(s1 + 0x24)), obj);
                if (!(*(u32 *)(s1 + 0x64) & 0x80)) {
                    s32 angleIdx = ((s32)(*(f32 *)(s1 + 0x84) * 2607.5945f) + 0x1000) & 0x3FFF;
                    *(f32 *)(s1 + 0xA4) = D_0017D620[angleIdx];
                }
                if (!(*(u32 *)(s1 + 0x64) & 0x800)) {
                    s32 rawAngle = (s32)(*(f32 *)(s1 + 0x78) * 2607.5945f);
                    *(f32 *)(s1 + 0xA0) = D_0017D620[rawAngle & 0x3FFF];
                    *(f32 *)(s1 + 0xA8) = D_0017D620[(rawAngle + 0x1000) & 0x3FFF];
                }
            }
        } else if (*(s16 *)(s1 + 0x6E) < 0) {
            ai_vehicle_follow_path(obj, 1);
        }
    }

post:
    if (!(*(u32 *)(s1 + 0x64) & 0x8000)) {
        if (((*(u32 *)(s1 + 0x64) >> 28) & 3) != 0) {
            f32 diff = *(f32 *)(s1 + 0x7C) - *(f32 *)(s1 + 0x74);
            if (diff < 3.1415927f) {
                diff += 6.2831855f;
            }
            if (diff > 3.1415927f) {
                diff -= 6.2831855f;
            }
            if (diff != 0.0f) {
                if (*(u32 *)(s1 + 0x64) & 2) {
                    *(f32 *)(s1 + 0x50) = *(f32 *)(s1 + 0x4C) * 0.25f;
                }
                *(u32 *)(s1 + 0x64) |= 0x8000;
            }
        }
    } else {
        if (((*(u32 *)(s1 + 0x64) >> 28) & 3) == 0) {
            *(u32 *)(s1 + 0x64) &= ~0x8000;
            *(f32 *)(s1 + 0x50) = *(f32 *)(s1 + 0x4C);
        }
    }

    if (*(f32 *)(s1 + 0x50) < *(f32 *)(s1 + 0x4C) * 0.125f && *(s32 *)(s1 + 0x68) == 0) {
        *(f32 *)(s1 + 0x50) = *(f32 *)(s1 + 0x4C);
    }

    return retStatus;
}
