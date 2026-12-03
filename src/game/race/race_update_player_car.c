/* @orig func_00174D00 0x00174D00 */
#include "ps2types.h"

/*
 * External function prototypes
 */
extern void pad_set_small_motor(s32 index, s32 enable);
extern void pad_set_large_motor(s32 index, s32 val);
extern void car_process_player_input(void *obj, void *sub_obj, s32 delta_time);
extern void car_update_draft_meter(f32 dist, void *obj, void *target, s32 delta_time);
extern void race_car_handle_inbox(void *obj);

/*
 * Global variables referenced via $gp offsets
 */
extern void *D_00170000; /* base placeholder if needed, resolved at link time */
extern void *D_00000B8C[];
extern s32 D_00000BC8;
extern struct UnknownAD0 *D_00000AD0;
extern s32 D_00000AE0;
extern s32 D_00000AEC;
extern u8 D_00000AF4;
extern void *D_00000BB0;
extern void *D_00000BB4;
extern s32 D_00000C24[];

struct TargetObj {
    u8 pad0[0x40];
    f32 posX;      /* 0x40 */
    f32 pad44;     /* 0x44 */
    f32 posZ;      /* 0x48 */
};

struct SubStruct0 {
    u8 id;          /* 0x00 */
    u8 pad1[7];
    s32 timer0;     /* 0x08 */
    u8 padC[0x10];
    s32 timer1;     /* 0x1C */
    u8 pad20[8];
    s32 timer2;     /* 0x28 */
    u8 pad2C[4];
    s32 flag30;     /* 0x30 */
    u8 pad34[4];
    s32 timer3;     /* 0x38 */
    s32 timer4;     /* 0x3C */
};

_Static_assert(__builtin_offsetof(struct SubStruct0, timer0) == 0x08, "timer0");
_Static_assert(__builtin_offsetof(struct SubStruct0, timer1) == 0x1C, "timer1");
_Static_assert(__builtin_offsetof(struct SubStruct0, timer2) == 0x28, "timer2");
_Static_assert(__builtin_offsetof(struct SubStruct0, flag30) == 0x30, "flag30");
_Static_assert(__builtin_offsetof(struct SubStruct0, timer3) == 0x38, "timer3");
_Static_assert(__builtin_offsetof(struct SubStruct0, timer4) == 0x3C, "timer4");

struct SubStructEC {
    u8 pad0[0x34];
    u8 flags34;     /* 0x34 */
    u8 pad35[3];
    f32 val38;      /* 0x38 */
    f32 val3C;      /* 0x3C */
    s32 val40;      /* 0x40 */
};

struct UnknownAD0 {
    u8 pad0[0x28];
    s32 unk28;      /* 0x28 */
    s32 unk2C;      /* 0x2C */
};

struct MainObj {
    u8 pad0[0x40];
    f32 posX;               /* 0x40 */
    f32 pad44;              /* 0x44 */
    f32 posZ;               /* 0x48 */
    u8 pad4C[0x6C];
    u8 unkB8;               /* 0xB8 */
    u8 padB9[7];
    u16 flagsC0;            /* 0xC0 */
    u8 padC2[0x2A];
    struct SubStructEC *subEC; /* 0xEC */
    s8 targetIdx;           /* 0xF0 */
    u8 padF1[0x1B];
    s32 state10C;           /* 0x10C */
    u8 pad110[0x48];
    struct SubStruct0 *sub158; /* 0x158 */
};

/*
 * Updates an entity's internal timers, target distance, sub-states,
 * and audio/effect channels based on elapsed time (integer ticks in $a1, not a float).
 */
void race_update_player_car(struct MainObj *obj, s32 deltaTime) {
    struct SubStruct0 *sub0;
    struct TargetObj *target;
    f32 dist;

    if (obj->unkB8 != 0) {
        race_car_handle_inbox(obj);
    }

    sub0 = obj->sub158;

    if (sub0->timer1 >= 0) {
        sub0->timer1 -= deltaTime;
    }
    if (sub0->timer2 >= 0) {
        sub0->timer2 -= deltaTime;
    }
    sub0->flag30 = 0;

    target = NULL;
    dist = 0.0f;
    if (obj->targetIdx > 0) {
        target = (struct TargetObj *)D_00000B8C[obj->targetIdx];
        if (target != NULL) {
            f32 dx = obj->posX - target->posX;
            f32 dz = obj->posZ - target->posZ;
            dist = __builtin_sqrtf(dx * dx + dz * dz);
        }
    }

    car_update_draft_meter(dist, obj, target, deltaTime);
    car_process_player_input(obj, &obj->subEC->flags34, deltaTime);

    if (obj->state10C != 0) {
        obj->subEC->flags34 |= 2;
        obj->subEC->val3C = 1.0f;
        obj->subEC->flags34 |= 8;
        obj->subEC->val40 = 0;
        obj->subEC->flags34 |= 1;
        if ((obj->flagsC0 & 1) != 0) {
            obj->subEC->val38 = 1.0f;
        } else {
            obj->subEC->val38 = -1.0f;
        }
    } else {
        if (D_00000BC8 < 0xE10) {
            obj->subEC->flags34 |= 2;
            obj->subEC->val3C = 1.0f;
        } else if (D_00000AD0->unk28 == 1 && sub0->timer0 > 0) {
            sub0->timer0 -= deltaTime;
            if (sub0->timer0 <= 0) {
                sub0->timer0 = 0;
                obj->state10C = D_00000BC8 - 0xE10 + deltaTime;
                if (D_00000AD0->unk2C == 0) {
                    D_00000C24[sub0->id * 23] = obj->state10C;
                }
                if (D_00000AE0 == 1) {
                    D_00000AEC = 1;
                } else {
                    struct MainObj *other = (struct MainObj *)D_00000BB0;
                    if (obj == other) {
                        other = (struct MainObj *)D_00000BB4;
                    }
                    if (other->sub158->timer0 <= 0) {
                        D_00000AEC = 1;
                    }
                }
            }
        }
    }

    if (sub0->timer3 > 0) {
        sub0->timer3 -= deltaTime * 2;
        if (D_00000AF4 == 4) {
            pad_set_small_motor(sub0->id, sub0->timer3);
        }
    } else {
        pad_set_small_motor(sub0->id, 0);
    }

    if (sub0->timer4 > 0 && D_00000AF4 == 4) {
        pad_set_large_motor(sub0->id, sub0->timer4);
        sub0->timer4 -= deltaTime;
    } else {
        pad_set_large_motor(sub0->id, 0);
    }
}
