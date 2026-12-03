/* @orig func_00177140 0x00177140 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern s32 math_rand_next_a(void); /* func_00127ED0 */
extern void fx_emitter_enable_by_group(s32 index); /* func_00134340 */
extern s32 stream_voice_enqueue(u16 param_1, u32 param_2, s32 param_3); /* func_00125200 */
extern s32 ctos_pick_cue(u32 eventIndex, s32 param_2); /* func_00125B50 */
extern s32 ctos_get_bucket_first(s32 arg); /* func_00125CF0 */
extern void *cam_director_get_active(s32 index); /* func_0015DA30 */
extern void cam_director_trigger_finish(s32 index); /* func_0015DEA0 */

/*
 * Global variables (referenced via $gp offsets and absolute addresses)
 */
extern s32 D_001F21DC;
extern u8 D_001F21E4;
extern void *D_001F21C0;
extern s32 D_001F22B8;
extern s8 D_001F2145;
extern s32 D_001F2270;
extern s32 D_001F21D0;
extern void *D_001F22A0;
extern void *D_001F22A4;
extern void *D_001F1CA0;
extern s32 D_001F2314[];
extern s32 D_001F1CA4[];

/**
 * func_00177140
 * Handles racer state updates, sound/event triggering, and camera/target tracking.
 */
void race_on_car_finish(u8 *obj)
{
    u8 *targetObj;

    if (D_001F21DC < 0 && D_001F21E4 == 4) {
        fx_emitter_enable_by_group(*(s8 *)(obj + 0xF0));

        if (*(u8 *)(obj + 0xC6) == 1) {
            u8 *gpStruct = (u8 *)D_001F21C0;

            if (*(s32 *)(gpStruct + 0x2C) == 0) {
                u8 *subPtr = *(u8 **)(obj + 0x158);
                u32 idx = *subPtr;
                D_001F2314[idx * 23] = D_001F22B8 - 0xE10;
            }

            if (D_001F2145 < 0 && D_001F2270 >= 2) {
                s32 racerIdx = *(s8 *)(obj + 0xF0);
                s32 soundType;
                s32 soundId = -1;

                if (racerIdx == 0) {
                    soundType = 5;
                } else if (racerIdx == D_001F2270 - 1) {
                    soundType = 7;
                } else {
                    soundType = 6;
                    if (*(s32 *)(gpStruct + 0x34) >= 0 && (math_rand_next_a() & 1)) {
                        soundId = ctos_get_bucket_first(0x46);
                        if (soundId >= 0) {
                            soundId += (racerIdx * 2 + 0xD) + (math_rand_next_a() & 1);
                        }
                    }
                }

                if (soundId < 0) {
                    soundId = ctos_pick_cue(soundType, 0);
                }

                if (soundId >= 0) {
                    stream_voice_enqueue(soundId, (u32)obj, 0);
                }
            }

            if (D_001F21D0 == 2) {
                targetObj = (u8 *)D_001F22A0;
                if (obj == targetObj) {
                    targetObj = (u8 *)D_001F22A4;
                }

                if (*(s32 *)((u8 *)D_001F21C0 + 0x28) == 1) {
                    u8 *ptr = *(u8 **)(targetObj + 0x158);
                    if (*(s32 *)(ptr + 8) <= 0) {
                        D_001F21DC = 0x78;
                    }
                } else if (*(s32 *)(targetObj + 0x10C) != 0) {
                    D_001F21DC = 0x78;
                }
            } else {
                D_001F21DC = 0x78;
            }
        } else if (D_001F21D0 == 0 && obj == (u8 *)D_001F1CA0) {
            D_001F21DC = 0x3840;
        }
    }

    *(s32 *)(obj + 0x10C) = D_001F22B8 - 0xE10;

    if (*(u8 *)(obj + 0xC6) == 1) {
        u8 *ptr = *(u8 **)(obj + 0x158);
        *(s32 *)(ptr + 8) = 0;
    }

    {
        u8 *info = (u8 *)cam_director_get_active(0);
        s32 camIdx = *(s32 *)(info + 0x40);

        if (D_001F1CA4[camIdx * 5] == *(s32 *)(obj + 0xA8)) {
            cam_director_trigger_finish(0);
        } else if (D_001F21D0 >= 2) {
            info = (u8 *)cam_director_get_active(1);
            camIdx = *(s32 *)(info + 0x40);
            if (D_001F1CA4[camIdx * 5] == *(s32 *)(obj + 0xA8)) {
                cam_director_trigger_finish(1);
            }
        }
    }
}
