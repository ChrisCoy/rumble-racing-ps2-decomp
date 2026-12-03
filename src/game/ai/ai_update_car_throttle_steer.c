/* @orig func_001760B0 0x001760B0 */
#include "ps2types.h"

/*
 * Rumble Racing (SLUS_201.74)
 * func_001760B0: AI vehicle update routine
 * Iterates through active vehicles and updates vehicle AI states, steering,
 * target speeds, throttle, timers, and path following parameters.
 */

struct SubData {
    u8 pad0[0x10];
    void *unk10;          /* 0x10 */
    u8 pad14[0x38];
    f32 unk4C;           /* 0x4c */
    u8 pad50[0x2c];
    void *unk7C;          /* 0x7c */
    u8 pad80[0x630];
    u8 unk6B0;           /* 0x6b0 */
    u8 pad6B1[0x1f];
    f32 unk6D0;          /* 0x6d0 */
    f32 unk6D4;          /* 0x6d4 */
    u8 pad6D8[0x30c];
    f32 unk9E4;          /* 0x9e4 */
    f32 unk9E8;          /* 0x9e8 */
    u8 pad9EC[0x8];
    u32 unk9F4;          /* 0x9f4 */
    u8 pad9F8[0x14];
    f32 unkA0C;          /* 0xa0c */
};

struct TrackNode {
    u8 pad0[0x16];
    u8 unk16;            /* 0x16 */
    u8 pad17[0x3];
    u8 unk1A;            /* 0x1a */
    u8 pad1B[0x5];
};

struct AIState {
    u8 pad0[0x10];
    struct TrackNode *trackNodes; /* 0x10 */
    u32 flags;                   /* 0x14 */
    u8 pad18[0x14];
    f32 steerTarget;             /* 0x2c */
    f32 unk30;                   /* 0x30 */
    f32 throttle;                /* 0x34 */
    u8 gear;                     /* 0x38 */
    u8 unk39;                    /* 0x39 */
    u8 unk3A;                    /* 0x3a */
    u8 pad3B[2];
    u8 rank;                     /* 0x3d */
    u8 unk3E;                    /* 0x3e */
    u8 unk3F;                    /* 0x3f */
    u8 unk40;                    /* 0x40 */
    u8 unk41;                    /* 0x41 */
    u8 pad42[2];
    f32 speedTarget;             /* 0x44 */
    f32 speed;                   /* 0x48 */
    u8 pad4C[4];
    s16 currentNode;             /* 0x50 */
    s16 targetNode;              /* 0x52 */
    u8 pad54[4];
    s32 totalTime;               /* 0x58 */
    s32 timer5C;                 /* 0x5c */
    s32 timer60;                 /* 0x60 */
    s32 timer64;                 /* 0x64 */
    s32 timer68;                 /* 0x68 */
    s32 timer6C;                 /* 0x6c */
    s32 timer70;                 /* 0x70 */
    s32 unk74;                   /* 0x74 */
    s32 unk78;                   /* 0x78 */
    u8 pad7C[4];
    s32 unk80;                   /* 0x80 */
    u8 pad84[12];
    struct Vehicle *targetVehicle; /* 0x90 */
};

struct CollisionSlot {
    s8 type;                     /* 0x0 */
    u8 pad1[7];
};

struct Vehicle {
    u8 pad0[0x40];
    f32 posX;                    /* 0x40 */
    f32 posY;                    /* 0x44 */
    f32 posZ;                    /* 0x48 */
    u8 pad4C[0x74];
    u16 flagsC0;                 /* 0xc0 */
    u8 padC2[0x16];
    f32 currentSpeed;            /* 0xd8 */
    u8 padDC[0x10];
    struct SubData *subData;     /* 0xec */
    s8 unkF0;                    /* 0xf0 */
    u8 padF1[0x1b];
    s32 timer10C;                /* 0x10c */
    u8 pad110[4];
    f32 maxSpeed;                /* 0x114 */
    f32 baseSpeed;               /* 0x118 */
    f32 unk11C;                  /* 0x11c */
    u32 vehicleFlags;            /* 0x120 */
    u8 pad124[0x10];
    s8 slotType0;                /* 0x134 */
    s8 slotType1;                /* 0x135 */
    u8 numSlots;                 /* 0x136 */
    u8 unk137;                   /* 0x137 */
    struct CollisionSlot slots[1]; /* 0x138 */
    u8 pad140[0x18];
    struct AIState *ai;          /* 0x158 */
    struct Vehicle *next;        /* 0x15c */
};

static inline f32 r5900_sqrtf(f32 x) {
    return sqrtf(x);
}

extern struct Vehicle *D_001F2868;
extern s32 D_001F22B8;
extern u8 D_001F2172[];
extern u8 D_001EAC8C[];
extern f32 D_001E8490[];
extern s32 D_001F21D0;
extern f32 D_0022873C;
extern s32 D_001F2270;

extern f32 math_calc_heading_diff(f32, struct AIState *, void *, f32 *);
extern f32 math_angle_diff(f32, f32);
extern s32 race_dist_to_nearest_player(struct Vehicle *);
extern s32 track_curve_get_count(void);
extern void race_check_car_respawn(struct Vehicle *);
extern void ai_update_stunt_timers(struct Vehicle *, s32);

/* The original uses only s0..s4 and $f20/$f21: keep GCC off every other callee-saved register so the
   caller's values survive exactly as in the original (callees spill them; deeper code reads the spills). */
register u32 __res_s5 __asm__("$21");
register u32 __res_s6 __asm__("$22");
register u32 __res_s7 __asm__("$23");
register u32 __res_s8 __asm__("$30");
register f32 __res_f22 __asm__("$f22");
register f32 __res_f23 __asm__("$f23");
register f32 __res_f24 __asm__("$f24");
register f32 __res_f25 __asm__("$f25");
register f32 __res_f26 __asm__("$f26");
register f32 __res_f27 __asm__("$f27");
register f32 __res_f28 __asm__("$f28");
register f32 __res_f29 __asm__("$f29");
register f32 __res_f30 __asm__("$f30");
register f32 __res_f31 __asm__("$f31");

void ai_update_car_throttle_steer(s32 deltaTime) {
    struct Vehicle *veh = D_001F2868;

    while (veh != NULL) {
        struct AIState *ai = veh->ai;

        if (ai->timer6C >= 0) {
            ai->timer6C -= deltaTime;
        }

        if (ai->timer70 < 0) {
            if (veh->subData->unk9F4 & 0x20000000) {
                veh->subData->unk9F4 &= ~0x20000000;
            }
        } else {
            ai->timer70 -= deltaTime;
            if (!(veh->subData->unk9F4 & 0x20000000)) {
                veh->subData->unk9F4 |= 0x20000000;
            }
        }

        if (ai->timer60 >= 0) {
            ai->timer60 -= deltaTime;
        }

        if (ai->timer68 >= 0) {
            ai->timer68 -= deltaTime;
        }

        if (D_001F22B8 < 3600) {
            ai->steerTarget = 0.0f;
            ai->throttle = 1.0f;
            ai->gear = 2;
        } else if (veh->timer10C != 0) {
            ai->timer70 = -1;
            if (veh->flagsC0 & 1) {
                ai->steerTarget = veh->subData->unk4C;
            } else {
                ai->steerTarget = -veh->subData->unk4C;
            }
            ai->throttle = 1.0f;
            if (veh->unkF0 == 0 && D_001F22B8 < veh->timer10C + 12000) {
                ai->gear = 0;
            } else {
                ai->gear = 2;
            }
        } else {
            f32 stackF4;
            f32 steerVal;
            f32 speedFactor;
            f32 steerAngle;
            f32 targetSpeed;
            s32 i;
            s32 foundSlot;

            if (veh->slotType0 == 8 || veh->slotType1 == 8) {
                foundSlot = 0;
                for (i = 0; i < (s32)veh->numSlots; i++) {
                    s8 type = veh->slots[i].type;
                    if (type == 11 || type == 7 || type == 2 || type == 0) {
                        foundSlot = 1;
                    }
                }
                if (foundSlot) {
                    if (veh->slotType0 == 8) {
                        veh->ai->unk74 = 0;
                    } else {
                        veh->ai->unk78 = 0;
                    }
                }
            }

            steerVal = math_calc_heading_diff(0.0f, ai, &veh->posX, &stackF4);
            if (stackF4 < 0.125f) {
                steerVal = 0.0f;
            }
            ai->unk30 = steerVal;

            speedFactor = math_angle_diff(steerVal, veh->unk11C);
            if (veh->currentSpeed > veh->baseSpeed * 0.7f) {
                f32 speedRatio = veh->currentSpeed / veh->baseSpeed;
                if (speedRatio > 1.0f) {
                    speedRatio = 1.0f;
                }
                speedFactor *= (1.0f - speedRatio * 0.3f);
            }

            {
                f32 slip = (veh->subData->unk6D0 + veh->subData->unk6D4) * 0.5f;
                if (slip > 0.02f) {
                    speedFactor *= (1.0f + slip);
                }
            }

            {
                f32 maxSteer = veh->subData->unk4C;
                if (speedFactor > maxSteer) {
                    steerAngle = maxSteer;
                } else {
                    steerAngle = speedFactor;
                }
                if (steerAngle < -maxSteer) {
                    steerAngle = -maxSteer;
                }
            }

            {
                f32 absAngle = (steerAngle < 0.0f) ? -steerAngle : steerAngle;
                struct TrackNode *node = &ai->trackNodes[ai->currentNode];
                targetSpeed = ai->speedTarget;

                if (node->unk1A != 0) {
                    f32 trackMod = 1.0f - (f32)node->unk1A * 0.01f;
                    if (veh->vehicleFlags & 0x80) {
                        trackMod -= 0.25f;
                    }
                    if (veh->vehicleFlags & 0x400) {
                        trackMod += 0.1f;
                    }
                    trackMod += D_001E8490[D_001EAC8C[D_001F2172[veh->unk137 * 8] * 28]];
                    if (trackMod < 1.0f) {
                        trackMod = ((trackMod * 175.0f) * 93.8666f) * 0.0008f;  /* three separate multiplies (no folding) */
                        if (targetSpeed > trackMod) {
                            targetSpeed = trackMod;
                        }
                        if (veh->slotType0 == 10) {
                            ai->unk74 = 0;
                        } else if (veh->slotType0 == 6) {
                            ai->unk74 = 2400;
                        }
                        if (veh->slotType1 == 10) {
                            ai->unk78 = 0;
                        } else if (veh->slotType1 == 6) {
                            ai->unk78 = 2400;
                        }
                    }
                } else {
                    if (veh->vehicleFlags & 0x40) {
                        targetSpeed += 1.1263992f;
                    }
                    if (absAngle < 0.19634955f &&
                        (veh->slotType0 == 6 || veh->slotType1 == 6) &&
                        ai->targetNode >= 0 &&
                        ai->trackNodes[ai->targetNode].unk1A == 0) {
                        if (veh->slotType0 == 6) {
                            ai->unk74 = 0;
                        }
                        if (veh->slotType1 == 6) {
                            ai->unk78 = 0;
                        }
                    }
                }

                if (veh->vehicleFlags & 0x480) {
                    if (veh->vehicleFlags & 0x80) {
                        absAngle *= 1.5f;
                    } else {
                        absAngle *= 0.8f;
                    }
                }

                if (absAngle >= 1.5707964f) {
                    targetSpeed *= 0.3f;
                } else if (absAngle >= 1.0471976f) {
                    targetSpeed *= 0.5f;
                } else if (absAngle >= 0.7853982f) {
                    targetSpeed *= 0.65f;
                } else if (absAngle >= 0.62831855f) {
                    targetSpeed *= 0.75f;
                } else if (absAngle >= 0.44879895f) {
                    targetSpeed *= 0.85f;
                } else if (absAngle >= 0.31415927f) {
                    targetSpeed *= 0.95f;
                }

                if (ai->timer68 > 0) {
                    struct Vehicle *targetVeh = ai->targetVehicle;
                    if ((*(u8 *)((u8 *)targetVeh + 0xc6) == 1 && ai->unk40 == 0 && ai->unk41 == 0) ||
                        targetVeh->ai->rank < ai->rank) {
                        f32 dx = veh->posX - targetVeh->posX;
                        f32 dz = veh->posZ - targetVeh->posZ;
                        f32 distSq = dx * dx + dz * dz;
                        f32 dist;
                        dist = r5900_sqrtf(distSq);
                        if (dist < 0.75f) {
                            targetSpeed *= 0.7f;
                        } else if (dist < 1.25f) {
                            targetSpeed *= 0.85f;
                        }
                    }
                }

                ai->speedTarget = targetSpeed;
            }

            if (ai->timer64 > 6000) {
                ai->timer64 = -1;
                race_check_car_respawn(veh);
            }

            if (ai->timer5C < 0) {
                if (ai->timer5C < -899 &&
                    *(s16 *)((u8 *)veh->subData->unk10 + 0xa0) != 0) {
                    f32 diff = steerVal - veh->unk11C;
                    f32 absDiff = (diff < 0.0f) ? -diff : diff;
                    if (veh->currentSpeed < 0.7509328f ||
                        (absDiff > 0.5235988f && veh->currentSpeed < 2.6282647f)) {
                        ai->timer5C = 1500;
                        race_check_car_respawn(veh);
                    }
                }
            }
            /* the original falls through into this block after the reset above (timer5C re-read) */
            if (ai->timer5C >= 0) {
                if (ai->timer5C < 600 &&
                    *(s16 *)((u8 *)veh->subData->unk10 + 0xa0) != 0) {
                    ai->timer5C = 0;
                    if (ai->unk39 == 0) {
                        race_check_car_respawn(veh);
                    }
                } else {
                    steerAngle = -steerAngle;
                }
            }

            if (!(ai->flags & 0x20)) {
                if (D_001F22B8 < 6000) {
                    s32 delay = (0x40 - (s32)ai->unk3A) * 2400;
                    if (delay < 0) {
                        delay += 0x3f;
                    }
                    if (D_001F22B8 < (delay >> 6) + 3600) {
                        steerAngle = 0.0f;
                    }
                }
                if (ai->unk80 == 0) {
                    ai->steerTarget = steerAngle;
                } else {
                    ai->steerTarget = 0.0f;
                }
            } else {
                ai->steerTarget = 0.0f;
            }

            if (ai->flags & 0x20) {
                ai->throttle = 1.0f;
                ai->gear = 2;
            } else if (ai->timer5C >= 0) {
                ai->throttle = 1.0f;
                ai->gear = 1;
            } else {
                f32 speedLimit = veh->maxSpeed;

                if (D_001F21D0 > 0 &&
                    (ai->unk3E == 0 || (ai->unk3F < 2 && ai->unk3E == 1))) {
                    s32 valS2 = race_dist_to_nearest_player(veh);
                    s32 valA0;
                    s32 threshold;

                    if (ai->unk3E == 0) {
                        valA0 = track_curve_get_count() >> 6;
                    } else {
                        valA0 = track_curve_get_count() >> 5;
                    }

                    threshold = (s32)((f32)valA0 - (1.0f - D_0022873C) * 1.2f * (f32)valA0);
                    valA0 = track_curve_get_count() >> 3;

                    if (threshold < valS2) {
                        f32 factor = (f32)ai->unk3E * 0.2f + 0.2f + (f32)ai->unk3A * 0.002f;
                        if (valS2 < valA0) {
                            factor += (1.0f - factor) * (1.0f - (f32)(valS2 - threshold) / (f32)(valA0 - threshold));
                        }
                        if (factor > 1.0f) {
                            factor = 1.0f;
                        }
                        if (veh->unkF0 == D_001F2270 - 2) {
                            f32 adj = factor - 0.25f;
                            if (adj < 0.25f) {
                                adj = 0.25f;
                            }
                            speedLimit *= adj;
                        } else {
                            speedLimit *= factor;
                        }
                    }
                }

                ai->speed = speedLimit;

                {
                    f32 subSpeed = *(f32 *)((u8 *)veh->subData->unk7C + 0x30);
                    f32 clampedSubSpeed;
                    f32 ratio;

                    if (subSpeed > 15.769588f) {
                        clampedSubSpeed = 15.769588f;
                    } else if (subSpeed < 3.754664f) {
                        clampedSubSpeed = 3.754664f;
                    } else {
                        clampedSubSpeed = subSpeed;
                    }

                    veh->subData->unk9E4 = speedLimit * 93.8666f * 0.0008f + 0.056319956f;
                    ratio = veh->subData->unk9E4;

                    if (ratio > clampedSubSpeed) {
                        veh->subData->unk9E8 = (ratio - clampedSubSpeed) / (15.769588f - clampedSubSpeed) + 1.0f;
                    } else {
                        veh->subData->unk9E8 = (ratio - 3.754664f) / (clampedSubSpeed - 3.754664f);
                    }
                }

                {
                    f32 effTarget = ai->speedTarget;
                    f32 speedDiff;

                    if ((ai->flags & 0x4000) && effTarget > veh->baseSpeed * 0.75f) {
                        effTarget = veh->baseSpeed * 0.75f;
                    }

                    speedDiff = veh->currentSpeed - effTarget;
                    if (speedDiff <= 0.0f) {
                        ai->gear = 0;
                        if (effTarget > 6.0074625f) {
                            ai->throttle = 1.0f;
                        } else {
                            f32 th = -speedDiff / 0.6007462f;
                            if (th < 0.0f) {
                                th = 0.0f;
                            } else if (th > 1.0f) {
                                th = 1.0f;
                            }
                            ai->throttle = th;
                        }
                    } else if (speedDiff <= 0.3754664f && effTarget >= 0.7509328f) {
                        ai->gear = 0;
                        ai->throttle = 0.0f;
                    } else if (speedDiff > 2.2527983f || effTarget < 0.7509328f) {
                        ai->gear = 2;
                        ai->throttle = 1.0f;
                    } else {
                        f32 th = speedDiff / 1.1263992f;
                        ai->gear = 1;
                        if (th < 0.0f) {
                            th = 0.0f;
                        } else if (th > 1.0f) {
                            th = 1.0f;
                        }
                        ai->throttle = th;
                    }
                }
            }

            if (veh->subData->unk6B0 == 0 && veh->subData->unkA0C > 0.625f) {
                ai->throttle = 0.0f;
            }

            if (ai->timer5C > -3600) {
                ai->timer5C -= deltaTime;
            }

            if (ai->timer64 < 0) {
                if (veh->currentSpeed < veh->baseSpeed * 0.25f) {
                    ai->timer64 = deltaTime;
                }
            } else if (veh->currentSpeed < veh->baseSpeed * 0.25f) {
                ai->timer64 += deltaTime;
            } else {
                ai->timer64 = -1;
            }

            ai_update_stunt_timers(veh, deltaTime);
            ai->totalTime += deltaTime;
        }

        veh = veh->next;
    }
}
