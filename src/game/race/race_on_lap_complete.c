/* @orig func_00177400 0x00177400 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern void hud_trigger_boost_popup(u8, f32); /* func_001D4400 */
extern s32 ctos_pick_cue(u32 eventIndex, s32 param_2); /* func_00125B50 */
extern s32 ctos_get_bucket_first(s32); /* func_00125CF0 */
extern void stream_voice_enqueue(s32, void *, s32); /* func_00125200 */

/*
 * Global variables at specific addresses
 */
extern void *D_001F21C0;  /* gp + 0x0ad0 */
extern s32 D_001F22B8;    /* gp + 0x0bc8 */
extern s8 D_001F2145;     /* gp + 0x0a55 */
extern u8 D_001F22CC[];   /* gp + 0x0bdc */
extern u8 D_001F22EC[];   /* gp + 0x0bfc */
extern u8 D_001F2310[];   /* gp + 0x0c20 */
extern u8 D_00228640[];   /* lui 0x23 + addiu -0x79c0 = 0x00228640 */

/*
 * func_00177400
 * Handles lap/checkpoint progression, split/best timing updates, sound cues,
 * and time tracking for a racing participant.
 */
void race_on_lap_complete(u8 *car) {
    u8 *extra;
    s32 lap_time;
    s32 laps_total;
    s16 current_lap;

    *(s16 *)(car + 0xF2) += 1;

    if (*(s32 *)((u8 *)D_001F21C0 + 0x28) == 1) {
        if (car[0xC6] == 1 && *(s32 *)(car + 0x10C) == 0) {
            extra = *(u8 **)(car + 0x158);
            *(s32 *)(extra + 0x08) += 36000;
            *(s32 *)(extra + 0x28) = 2400;
            *(s16 *)(extra + 0x2C) = 30;
            *(s16 *)(extra + 0x2E) = 1;
            hud_trigger_boost_popup( extra[0], 30.0f);
        }
    } else {
        lap_time = D_001F22B8 - *(s32 *)(car + 0x108);

        if (car[0xC6] == 1) {
            extra = *(u8 **)(car + 0x158);
            if (*(s32 *)((u8 *)D_001F21C0 + 0x2C) == 0) {
                u32 idx = (u32)extra[0] * 23;
                s16 cur_lap = *(s16 *)(car + 0xF2);

                *(s32 *)(D_001F22CC + idx * 4 + cur_lap * 4) = lap_time;
                *(s32 *)(D_001F22EC + idx * 4 + cur_lap * 4) = (s32)(s8)car[0xF0] + 1;

                if (*(s32 *)(D_001F2310 + idx * 4) == 0 || lap_time < *(s32 *)(D_001F2310 + idx * 4)) {
                    *(s32 *)(D_001F2310 + idx * 4) = lap_time;
                }
            }
        }

        {
            u8 type = car[0x137];
            u8 *stat_entry = D_00228640 + (u32)type * 24;
            u32 prev_div = *(u32 *)(stat_entry + 0x0C);
            u32 div_val = (u32)((s32)(lap_time + 1) / 12);

            if (div_val < prev_div || prev_div == 0) {
                *(u32 *)(stat_entry + 0x0C) = div_val;
            }
        }

        if (*(s32 *)(car + 0x110) == 0 || lap_time < *(s32 *)(car + 0x110)) {
            *(s32 *)(car + 0x110) = lap_time;
        }

        if (D_001F2145 < 0) {
            laps_total = *(s32 *)((u8 *)D_001F21C0 + 0x0C);
            if (laps_total > 1 && car[0xC6] == 1) {
                extra = *(u8 **)(car + 0x158);
                if (extra[0] == 0) {
                    s32 sound_id = -1;
                    current_lap = *(s16 *)(car + 0xF2);

                    if (current_lap == laps_total - 1) {
                        sound_id = ctos_pick_cue(0x3A, 0);
                    } else if (current_lap > 0 && current_lap < 9 && current_lap < laps_total) {
                        if (*(s32 *)((u8 *)D_001F21C0 + 0x34) >= 0) {
                            sound_id = ctos_get_bucket_first(0x46);
                            if (sound_id >= 0) {
                                sound_id += *(s16 *)(car + 0xF2) + 3;
                            }
                        }
                    }

                    if (sound_id >= 0) {
                        stream_voice_enqueue(sound_id, car, 1);
                    }
                }
            }
        }

        *(s32 *)(car + 0x104) = *(s32 *)(car + 0x108);
        *(s32 *)(car + 0x108) = D_001F22B8;
    }
}
