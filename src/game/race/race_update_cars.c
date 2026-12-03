/* @orig func_0017AE50 0x0017AE50 */
#include "ps2types.h"

/* Forward declarations of callees */
extern f32 math_atanf(f32);
extern void race_update_player_car(void *, u32);
extern void race_update_standings(s32 deltaTime);
extern void ai_update_car_throttle_steer(u32);
extern void race_on_car_finish(u8 *obj);
extern void race_update_car_progress(void *);
extern void ai_update_path_lookahead(void *car);
extern void ai_update_car_steering(void *, u32);
extern void car_powerup_update(void *, u32, u32);

/* Global variables and arrays accessed via gp offsets */
extern struct {
    u8 pad0[0xc];
    s32 unk0c;
    u8 pad1[0x18];
    s32 unk28;
} *D_00000AD0;

extern s32 D_00000AE0;
extern s32 D_00000B80;
extern void *D_00000B90[];
extern void *D_00000BB0[];
extern u32 D_0000112C[];
extern void *D_00001178;


/* Indirect call: EABI puts the float in $f12 and the pointer in $a0, exactly as the original. */
static inline void call_eabi_f_p(void *fn, f32 f, void *p)
{
    ((void (*)(f32, void *))fn)(f, p);
}

/*
 * func_0017AE50:
 * Updates actors/objects per-frame: processes lists of items, updates
 * sub-object states, transforms using VU0/COP2 vector math, and calculates
 * heading / atan2 angles.
 */
void race_update_cars(u32 time_delta)
{
    s32 i;
    u8 *node;

    race_update_standings(time_delta);

    for (i = 0; i < D_00000B80; i++) {
        race_update_car_progress(D_00000B90[i]);
    }

    if (D_00000AD0->unk28 != 1) {
        race_update_standings(0);
        for (i = 0; i < D_00000B80; i++) {
            u8 *item = (u8 *)D_00000B90[i];
            if (*(s32 *)(item + 0x10c) == 0) {
                if (*(s16 *)(item + 0xf2) >= D_00000AD0->unk0c) {
                    race_on_car_finish(item);
                }
            }
        }
    }

    for (i = 0; i < D_00000AE0; i++) {
        race_update_player_car(D_00000BB0[i], time_delta);
    }

    for (node = (u8 *)D_00001178; node != NULL; node = *(u8 **)(node + 0x15c)) {
        u32 mask = 0;
        if (*(s8 *)(node + 0x134) >= 0) {
            mask |= 1;
        }
        if (*(s8 *)(node + 0x135) >= 0) {
            mask |= 2;
        }
        car_powerup_update(node, time_delta, mask);
    }

    for (i = 0; i < D_00000AE0; i++) {
        u8 *obj = (u8 *)D_00000BB0[i];
        if (obj != NULL) {
            u8 *sub = *(u8 **)(obj + 0x158);
            u32 flags = 0;
            s32 k;
            for (k = 0; k < 2; k++) {
                if (*(s8 *)(obj + 0x134 + k) >= 0) {
                    u32 word = *(u32 *)((u8 *)&D_0000112C + i * 0x34 + k * 4);
                    if ((*(u32 *)(sub + 0xc) & word) != 0 &&
                        (*(u32 *)(sub + 0x10) & word) == 0) {
                        flags |= (1 << k);
                    }
                }
            }
            car_powerup_update(obj, time_delta, flags);
        }
    }

    for (node = (u8 *)D_00001178; node != NULL; node = *(u8 **)(node + 0x15c)) {
        if (*(s32 *)(node + 0x10c) == 0) {
            ai_update_path_lookahead(node);
        }
    }

    for (node = (u8 *)D_00001178; node != NULL; node = *(u8 **)(node + 0x15c)) {
        if (*(s32 *)(node + 0x10c) == 0) {
            ai_update_car_steering(node, time_delta);
        }
    }

    ai_update_car_throttle_steer(time_delta);

    for (node = (u8 *)D_00001178; node != NULL; node = *(u8 **)(node + 0x15c)) {
        u8 *sub_ec = *(u8 **)(node + 0xec);
        u8 *sub_158 = *(u8 **)(node + 0x158);
        u8 val_38 = *(u8 *)(sub_158 + 0x38);

        sub_ec[0x34] = 0;
        if (val_38 == 2) {
            sub_ec[0x34] |= 2;
            *(f32 *)(sub_ec + 0x3c) = *(f32 *)(sub_158 + 0x34);
        } else if (val_38 == 1) {
            sub_ec[0x34] |= 4;
            *(f32 *)(sub_ec + 0x3c) = *(f32 *)(sub_158 + 0x34);
        } else if (val_38 == 0) {
            sub_ec[0x34] |= 8;
            *(f32 *)(sub_ec + 0x40) = *(f32 *)(sub_158 + 0x34);
        }
        sub_ec[0x34] |= 1;
        *(f32 *)(sub_ec + 0x38) = *(f32 *)(sub_158 + 0x2c) / *(f32 *)(sub_ec + 0x4c);
    }

    for (i = 0; i < D_00000B80; i++) {
        u8 *obj = (u8 *)D_00000B90[i];
        u8 *obj_ec = *(u8 **)(obj + 0xec);
        void *cb = *(void **)(obj_ec + 8);
        f32 dt = (f32)(s32)time_delta / 1200.0f;
        u8 *inner;
        f32 val_154;
        f32 inv_val;
        f32 c8, c0, angle;

        call_eabi_f_p(cb, dt, obj_ec);   /* cb(self = obj_ec, dt) */

        obj = (u8 *)D_00000B90[i];
        inner = *(u8 **)(*(u8 **)(obj + 0xec) + 0xc);
        val_154 = *(f32 *)(inner + 0x154);
        *(f32 *)(obj + 0xd8) = val_154;
        inv_val = 1.0f / val_154;

        /* COP2 / VU0 vector transformation:
         * lqc2 vf1, 0x60(inner); qmtc2 inv_val, vf2; vmulbc vf1, vf1, vf2[w]; sqc2 vf1, 0(obj)
         */
        {
            const f32 *src60 = (const f32 *)(inner + 0x60);
            f32 *dst0 = (f32 *)obj;
            for (int k = 0; k < 4; k++) dst0[k] = src60[k] * inv_val;
        }

        inner = *(u8 **)(*(u8 **)(obj + 0xec) + 0xc);
        c8 = *(f32 *)(inner + 0xc8);
        c0 = *(f32 *)(inner + 0xc0);

        if (c8 == 0.0f) {
            if (c0 < 0.0f) {
                angle = -1.57079637f; /* -PI/2 */
            } else {
                angle = 1.57079637f;  /* PI/2 */
            }
        } else {
            f32 ratio = c0 / c8;
            if (c8 < 0.0f) {
                if (c0 < 0.0f) {
                    angle = math_atanf(ratio) - 3.14159274f;
                } else {
                    angle = math_atanf(ratio) + 3.14159274f;
                }
            } else {
                angle = math_atanf(ratio);
            }
        }
        *(f32 *)(obj + 0x11c) = -angle;
    }
}
