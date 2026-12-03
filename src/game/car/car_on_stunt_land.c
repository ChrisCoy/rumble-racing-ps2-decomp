/* @orig func_00175F20 0x00175F20 */
#include "ps2types.h"

/*
 * Struct definitions matching offsets used in func_00175F20
 */
struct SubStruct_158 {
    u8 id;              /* 0x00 */
    u8 pad01[0x1B];     /* 0x01..0x1B */
    s32 field_1C;       /* 0x1C */
    s32 timer;          /* 0x20 */
    s16 count;          /* 0x24 */
    u16 flags;          /* 0x26 */
};

struct TargetActor {
    u8 pad00[0xC6];     /* 0x00..0xC5 */
    u8 mode;            /* 0xC6 */
    u8 padC7[0x29];     /* 0xC7..0xEF */
    s8 state;           /* 0xF0 */
    u8 padF1[0x67];     /* 0xF1..0x157 */
    struct SubStruct_158 *sub_158; /* 0x158 */
};

struct GpStruct_AD0 {
    u8 pad00[0x28];
    s32 flag_28;        /* 0x28 */
    s32 flag_2C;        /* 0x2C */
};

/* External globals */
extern struct GpStruct_AD0 *D_001F21C0; /* 0x0AD0($gp) */
extern s32 D_001F2270;                  /* 0x0B80($gp) */
extern s32 D_001EB828;                  /* -0x5EC8($gp) */

/* Callee function prototypes */
extern void car_apply_powerup_status(struct TargetActor *actor, s32 arg1, s32 arg2, s32 arg3);
extern void hud_show_banner(u32 arg0, s32 arg1, f32 arg2);
extern s32 math_rand_next_a(void);
extern void audio_set_car_pitch_scale(u32 arg0, s32 arg1);

/*
 * func_00175F20:
 * Updates actor timer and secondary state, triggers visual/audio effects
 * based on input duration/parameter.
 */
void car_on_stunt_land(struct TargetActor *actor, s32 duration)
{
    f32 factor;
    struct SubStruct_158 *sub;

    if (duration > 0) {
        if (duration < 250) {
            factor = 0.0f;
        } else {
            factor = 0.5f * (f32)((duration + 1000) / 1000);
        }

        if (D_001F21C0->flag_28 == 0 && D_001F2270 >= 2 && actor->state == 0) {
            factor *= 0.75f;
        }

        car_apply_powerup_status(actor, 6, (s32)(factor * (f32)D_001EB828), 1);

        if (actor->mode == 1) {
            hud_show_banner(actor->sub_158->id, 0xC, factor);
        }
    }

    if (actor->mode == 1) {
        sub = actor->sub_158;
        if (D_001F21C0->flag_2C == 0) {
            sub->field_1C = 0x708;
            sub->timer = duration;
            if (duration < 0) {
                sub->count = -1;
            } else {
                sub->count = (s16)((sub->timer - 500) / 1000);
            }
            sub->flags = (u16)(math_rand_next_a() & 3);
        }
        audio_set_car_pitch_scale(sub->id, duration);
    }
}
