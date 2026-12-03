/* @orig func_001D0250 0x001D0250 */
#include "ps2types.h"

/* Forward declarations of callees */
extern s32 hud_format_racer_gap(void *a0, void *a1);
extern u8  hud_get_player_mode(void *a0);
extern void hud_set_telemetry_block(s32 index, u32 val0, u32 val1, u32 val2, u8 byte0, u8 byte1, u8 byte2);
extern void hud_set_field_12a4(s32 a0, s32 a1);
extern void hud_set_field_12a8(s32 a0, s32 a1);
extern void hud_set_player_state_flags(s32 a0, s32 a1);
extern void hud_set_race_pos_pair(s32 index, u32 val0, u32 val4);
extern void hud_set_lap_count(s32 a0, s32 a1);
extern void hud_set_speed_and_rpm(s32 index, u32 val1, u32 val2, u32 val3, f32 fval);
extern void hud_set_gear_or_state(s32 a0, s32 a1);

/* Extern global variables */
extern void *D_001F1CA0[];
extern s32 D_001F21C0;
extern s32 D_001F21D0;
extern s32 D_001F2270;
extern void *D_001F22A0;
extern s32 D_001F22B8;

/*
 * func_001D0250:
 * Updates vehicle/race state and HUD telemetry based on current elapsed delta time.
 */
void hud_update_player_telemetry(f32 dt, void *obj)
{
    s32 id;
    u8 *car;
    u8 *data;
    s8 flag;
    f32 fval;
    s32 cond;
    u8 mode;

    id = *(s32 *)((u8 *)obj + 0xC90);
    {
        /* Original 001D0288: `beqz $s0, 0x1d02ac` skips the mode check when car==NULL
         * (falls through reading low zero RAM). Use volatile addr so GCC does not trap on NULL. */
        u32 volatile car_addr = (u32)D_001F1CA0[id * 5];
        car = (u8 *)car_addr;
        if (car_addr != 0) {
            mode = car[0xC6];
            if (mode != 1 && mode != 7) {
                return;
            }
        }
    }

    data = *(u8 **)(car + 0xEC);
    flag = (s8)data[0x150];

    if (flag < 0 || D_001F22B8 < 0xE10 || *(s32 *)(car + 0x10C) != 0) {
        flag = 0;
        fval = *(f32 *)(data + 0xA4C);
    } else {
        if (flag <= 0) {
            flag = -1;
        }
        fval = *(f32 *)(data + 0xA4C);
    }

    hud_set_speed_and_rpm(*(s32 *)((u8 *)obj + 0xC90),
                  (s32)(fval / 0.07509328f),
                  (s32)*(f32 *)(data + 0x144),
                  (s32)flag,
                  *(f32 *)(data + 0x9DC));

    cond = (hud_format_racer_gap(car, (u8 *)obj + 0xC94) == 2);
    hud_set_gear_or_state(*(s32 *)((u8 *)obj + 0xC90), cond);

    hud_set_race_pos_pair(*(s32 *)((u8 *)obj + 0xC90), (s32)(s8)car[0xF0] + 1, 0);
    hud_set_lap_count(*(s32 *)((u8 *)obj + 0xC90), D_001F2270);

    {
        /* HUD race-time / lap-time values handed to func_001D3E70 */
        s32 raceTime = (s32)GP32(0xBC8);
        s32 lapTime;
        u32 showLap = 0;
        u32 blink = 0;
        u32 timerOn = 0;

        if ((s8)GP8(0xA55) >= 0) {
            raceTime = (s32)GP32(0xBC0);
        }
        lapTime = raceTime - *(s32 *)(car + 0x108);
        if (lapTime < 0x2EE0) {
            if (*(s16 *)(car + 0xF2) != 0) {
                showLap = 1;
                lapTime = *(s32 *)(car + 0x108) - *(s32 *)(car + 0x104);
            }
        }
        if (lapTime < 0) {
            lapTime = 0;
        }
        raceTime -= 0xE10;
        if (raceTime < 0) {
            raceTime = 0;
        }

        if (hud_get_player_mode(obj) >= 3) {
            f32 timer;
            raceTime = *(s32 *)(*(u8 **)(car + 0x158) + 8);
            if (raceTime < 0) {
                raceTime = 0;
            }
            timer = *(f32 *)((u8 *)obj + 0xC58);
            if (timer > 0.0f) {
                *(f32 *)((u8 *)obj + 0xC58) = timer - dt;
                timerOn = 1;
            } else if (raceTime < 0x2EE0) {
                blink = 1;
            }
        }

        hud_set_telemetry_block(*(s32 *)((u8 *)obj + 0xC90), raceTime, *(u32 *)(car + 0x110), lapTime,
                      showLap, blink, timerOn);
    }
    hud_set_field_12a4(*(s32 *)((u8 *)obj + 0xC90), *(s32 *)((u8 *)D_001F21C0 + 0xC));
    hud_set_field_12a8(*(s32 *)((u8 *)obj + 0xC90), (s32)*(s16 *)(car + 0xF2) + 1);

    mode = car[0xC6];
    if ((mode == 1 || mode == 7) && *(s32 *)(car + 0x10C) == 0) {
        s32 val;
        if (D_001F21D0 == 0) {
            val = 4;
        } else if (mode == 1) {
            u8 *ptr = *(u8 **)(car + 0x158);
            val = (u32)(u8)(ptr[1] + 1);
        } else {
            u8 *ptr = *(u8 **)((u8 *)D_001F22A0 + 0x158);
            val = (u32)(u8)(ptr[1] + 1);
        }
        hud_set_player_state_flags(*(s32 *)((u8 *)obj + 0xC90), val);
    } else {
        hud_set_player_state_flags(*(s32 *)((u8 *)obj + 0xC90), 0);
    }
}
