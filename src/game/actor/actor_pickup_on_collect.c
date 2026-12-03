/* @orig func_00180C00 0x00180C00 */
#include "ps2types.h"

/* Forward declarations of callees */
extern s32 stream_voice_enqueue(s32 a0, void *a1, s32 a2);
extern s32 ctos_pick_cue(s32 a0, s32 a1);
extern u32 math_rand_next_b(void);
extern void race_calc_progress_delta(void *a0, void *a1);
extern void race_calc_gap_dist_time(void *objA, void *objB, f32 *outDist, f32 *outTime);
extern void car_grant_powerup(void *a0, s32 a1);
extern void audio_play_3d_sfx(u32 id, void *dest, f32 scaleX, f32 scaleY);
extern void audio_3d_channel_stop(s16 a0);
extern void fx_wave_spawn(void *a0);

/* External data references */
extern s8 D_00000A55;
extern void *D_00000AD0;
extern s32 D_00000B80;
extern void *D_00000B8C[];
extern void *D_00000B90[];
extern void *D_00000B94[];
extern s32 D_00000AE0;
extern void *D_00000BB0;
extern void *D_00000BB4;
extern s32 D_00001204;
extern s32 D_00001208;
extern u8 D_001E85A0[];

/*
 * func_00180C00:
 * Evaluates car/track conditions, handles sound and AI/game logic state updates.
 */
s32 actor_pickup_on_collect(u8 *param_1, u8 *param_2) {
    s32 state;
    s32 pos;
    s32 prev_idx;
    s32 next_idx;
    u32 rand_val;
    s32 prob_acc;
    s32 i;
    f32 dist1;
    f32 dist2;
    u8 init_struct[0x40] __attribute__((aligned(16)));

    if (param_2 == NULL) {
        return 0;
    }

    if (param_2[0xC6] != 1 && param_2[0xC6] != 7) {
        return 0;
    }

    if ((s8)param_2[0x134] >= 0 && (s8)param_2[0x135] >= 0) {
        *(u128 *)&init_struct[0x00] = *(u128 *)(param_1 + 0x40);
        *(u32 *)&init_struct[0x10] = 1;
        *(f32 *)&init_struct[0x14] = *(f32 *)(param_1 + 0x74);
        *(f32 *)&init_struct[0x18] = 2.0f * *(f32 *)(param_1 + 0x74);
        *(f32 *)&init_struct[0x1C] = -*(f32 *)&init_struct[0x14];
        *(u32 *)&init_struct[0x20] = 0x3F800000;
        *(u32 *)&init_struct[0x24] = 0x3F28F5C3;
        *(u32 *)&init_struct[0x28] = 0x3E4CCCCD;
        *(u32 *)&init_struct[0x2C] = 0x3F000000;
        *(u32 *)&init_struct[0x30] = 0x3E800000;
        *(u32 *)&init_struct[0x34] = 0;
        fx_wave_spawn(init_struct);
        goto update_sound;
    }

    *(u128 *)&init_struct[0x00] = *(u128 *)(param_1 + 0x40);

    *(u32 *)&init_struct[0x10] = 1;
    *(f32 *)&init_struct[0x14] = *(f32 *)(param_1 + 0x74);
    *(f32 *)&init_struct[0x18] = 2.0f * *(f32 *)(param_1 + 0x74);
    *(f32 *)&init_struct[0x1C] = -*(f32 *)&init_struct[0x14];
    *(u32 *)&init_struct[0x20] = 0x3F28F5C3;
    *(u32 *)&init_struct[0x24] = 0x3F28F5C3;
    *(u32 *)&init_struct[0x28] = 0x3F800000;
    *(u32 *)&init_struct[0x2C] = 0x3F000000;
    *(u32 *)&init_struct[0x30] = 0x3F000000;
    *(u32 *)&init_struct[0x34] = 0;
    fx_wave_spawn(init_struct);

    if (param_2[0xC6] == 1 && D_00000A55 < 0) {
        s32 res = ctos_pick_cue(0x42, 4);
        if (res >= 0) {
            stream_voice_enqueue(res, param_2, 1);
        }
    }

    pos = (s8)param_2[0xF0];
    if (pos == 0) {
        prev_idx = D_00000B80 - 1;
    } else {
        prev_idx = pos - 1;
    }
    race_calc_progress_delta(param_2, D_00000B90[prev_idx]);

    if (pos == D_00000B80 - 1) {
        next_idx = 0;
    } else {
        next_idx = pos + 1;
    }
    race_calc_progress_delta(param_2, D_00000B90[next_idx]);

    rand_val = math_rand_next_b() % 100;

    if (pos > 0 && D_00000B80 < 8) {
        pos = 8 - (s8)param_2[0xF0];
    }

    prob_acc = 0;
    state = 0;
    for (i = 0; i < 12; i++) {
        state = i;
        if (rand_val < (u32)(prob_acc + D_001E85A0[pos + i * 8])) {
            break;
        }
        prob_acc += D_001E85A0[pos + i * 8];
    }

    if (i >= 12) {
        state = 6;
    }

    if (param_2[0xC6] == 7) {
        switch (state) {
        case 0:
        case 2:
        case 3:
        case 5:
        case 7:
        case 8:
            if (D_00000AE0 > 0 && *(s8 *)((u8 *)D_00000BB0 + 0xF0) < (s8)param_2[0xF0]) {
                if (D_00000AE0 < 2 || *(s8 *)((u8 *)D_00000BB4 + 0xF0) < (s8)param_2[0xF0]) {
                    state = 6;
                }
            }
            break;
        case 1:
        case 9:
            if (D_00000AE0 > 0 && *(s8 *)((u8 *)D_00000BB0 + 0xF0) != (s8)param_2[0xF0] - 1) {
                if (D_00000AE0 < 2 || *(s8 *)((u8 *)D_00000BB4 + 0xF0) != (s8)param_2[0xF0] - 1) {
                    state = 10;
                }
            }
            break;
        case 11:
            state = 6;
            break;
        default:
            break;
        }
    } else {
        if ((s8)param_2[0xF0] >= 5 &&
            *(s16 *)(param_2 + 0xF2) == *(s32 *)((u8 *)D_00000AD0 + 0xC) - 2 &&
            D_00000B80 >= 8) {
            state = 11;
        }

        if (state == 6) {
            if ((s8)param_2[0xF0] == 0) {
                void *target = NULL;
                dist1 = 0.0f;
                if ((s8)param_2[0xF0] < D_00000B80 - 1) {
                    target = D_00000B94[(s8)param_2[0xF0]];
                }
                if (target != NULL) {
                    race_calc_gap_dist_time(param_2, target, &dist1, 0);
                }
                if (dist1 > 500.0f) {
                    state = 10;
                }
            }
        } else if (state == 8 || state == 9 || state == 1) {
            void *target1 = NULL;
            void *target2 = NULL;
            dist1 = 0.0f;
            if ((s8)param_2[0xF0] > 0) {
                target1 = D_00000B8C[(s8)param_2[0xF0]];
            }
            if (target1 != NULL) {
                race_calc_gap_dist_time(param_2, target1, &dist1, 0);
            }

            if ((s8)param_2[0xF0] < D_00000B80 - 1) {
                target2 = D_00000B94[(s8)param_2[0xF0]];
            }
            if (target2 != NULL) {
                race_calc_gap_dist_time(param_2, target2, &dist2, 0);
                if (dist1 == 0.0f || dist2 < dist1) {
                    dist1 = dist2;
                }
            }
            if (dist1 > 1000.0f) {
                state = ((s8)param_2[0xF0] < 2) ? 0 : 6;
            }
        }
    }

    if (state == 11) {
        if (D_00001204 > 0 || D_00001208 > 0) {
            state = 6;
        } else {
            for (i = 0; i < D_00000B80; i++) {
                u8 *other = (u8 *)D_00000B90[i];
                if ((s8)other[0x134] == 11 || (s8)other[0x135] == 11) {
                    state = 1;
                    break;
                }
            }
        }
    }

    car_grant_powerup(param_2, state);

update_sound:
    if (*(s32 *)((u8 *)D_00000AD0 + 0x24) == 3) {
        *(s32 *)(param_1 + 0xEC) = 0x708;
    } else {
        *(s32 *)(param_1 + 0xEC) = 0x1C20;
    }

    audio_play_3d_sfx(0x121, param_2 + 0x40, 1.0f, 1.0f);

    if ((*(u32 *)(param_1 + 0xD4) & 0x01000000) != 0) {
        audio_3d_channel_stop(*(s16 *)(param_1 + 0xCE));
        *(u32 *)(param_1 + 0xD4) &= ~0x01000000;
        *(s16 *)(param_1 + 0xCE) = -1;
    }
    return 0;
}
